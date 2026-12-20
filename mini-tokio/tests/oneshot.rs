use mini_tokio::oneshot::channel;
use std::future::Future;
use std::pin::pin;
use std::sync::Arc;
use std::sync::atomic::{AtomicBool, Ordering};
use std::task::{Context, Poll, Wake, Waker};

#[test]
fn send_before_poll() {
    let (sender, receiver) = channel();
    sender.send(0);
    let mut cx = Context::from_waker(Waker::noop());
    assert_eq!(pin!(receiver).poll(&mut cx), Poll::Ready(0));
}

#[derive(Default)]
struct Flag(AtomicBool);

impl Wake for Flag {
    fn wake(self: Arc<Self>) {
        self.0.store(true, Ordering::Relaxed);
    }
}

#[test]
fn send_after_pending() {
    let (sender, receiver) = channel();
    let mut receiver = pin!(receiver);
    let flag = Arc::new(Flag::default());
    let waker = Waker::from(flag.clone());
    let mut cx = Context::from_waker(&waker);
    assert_eq!(receiver.as_mut().poll(&mut cx), Poll::Pending);
    flag.0.store(false, Ordering::Relaxed);
    std::thread::spawn(move || sender.send(42)).join().unwrap();
    assert!(flag.0.load(Ordering::Relaxed));
    assert_eq!(receiver.poll(&mut cx), Poll::Ready(42));
}

// Replacing the last handle invokes send before the second poll returns.
struct SendOnDrop(Option<mini_tokio::oneshot::Sender>);

impl Wake for SendOnDrop {
    fn wake(self: Arc<Self>) {
        panic!("unexpected wake of the previous waker");
    }
}

impl Drop for SendOnDrop {
    fn drop(&mut self) {
        self.0.take().unwrap().send(42);
    }
}

#[test]
fn replacing_waker_allows_reentrant_send() {
    let (sender, receiver) = channel();
    let mut receiver = pin!(receiver);
    let first = Waker::from(Arc::new(SendOnDrop(Some(sender))));
    let mut cx = Context::from_waker(&first);
    assert_eq!(receiver.as_mut().poll(&mut cx), Poll::Pending);
    drop(first);

    let flag = Arc::new(Flag::default());
    let second = Waker::from(flag.clone());
    let mut cx = Context::from_waker(&second);
    assert_eq!(receiver.as_mut().poll(&mut cx), Poll::Pending);
    assert!(flag.0.load(Ordering::Relaxed));
    assert_eq!(receiver.poll(&mut cx), Poll::Ready(42));
}

#[test]
fn race_send_against_first_poll() {
    let mut ready = 0;
    let mut pending = 0;
    for round in 0..1000 {
        let (sender, receiver) = channel();
        let mut receiver = pin!(receiver);
        let flag = Arc::new(Flag::default());
        let waker = Waker::from(flag.clone());
        let mut cx = Context::from_waker(&waker);
        let start = std::sync::Barrier::new(2);
        let first = std::thread::scope(|scope| {
            let send = || {
                start.wait();
                sender.send(42);
            };
            let mut poll = || {
                let mut cx = Context::from_waker(&waker);
                start.wait();
                receiver.as_mut().poll(&mut cx)
            };
            // Alternate roles to reduce bias from thread startup.
            if round % 2 == 0 {
                scope.spawn(send);
                poll()
            } else {
                let worker = scope.spawn(poll);
                send();
                worker.join().unwrap()
            }
        });

        // The scope joined the sender, including any wake after unlocking.
        match (first, flag.0.load(Ordering::Relaxed)) {
            (Poll::Ready(42), false) => ready += 1,
            (Poll::Pending, true) => {
                pending += 1;
                assert_eq!(receiver.poll(&mut cx), Poll::Ready(42));
            }
            outcome => panic!("round {round}: {outcome:?}"),
        }
    }
    eprintln!("Ready without wake: {ready}, Pending with wake: {pending}");
}
