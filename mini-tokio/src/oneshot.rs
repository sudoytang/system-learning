//! Lab 01: Deliver one usize across threads with safe std Rust.
//! No existing channels or spinning. Assume one send and no cancellation.
//! A waiting receiver must be woken and return the sent value.

use std::future::Future;
use std::pin::Pin;
use std::sync::{Arc, Mutex};
use std::task::{Context, Poll, Waker};

#[derive(Default)]
struct Shared {
    value: Option<usize>,
    waker: Option<Waker>,
}

pub struct Sender {
    shared: Arc<Mutex<Shared>>,
}

pub struct Receiver {
    shared: Arc<Mutex<Shared>>,
}

/// ```compile_fail,E0382
/// let (sender, _) = mini_tokio::oneshot::channel();
/// sender.send(1);
/// sender.send(2);
/// ```
pub fn channel() -> (Sender, Receiver) {
    let shared = Arc::new(Mutex::new(Shared::default()));
    (
        Sender {
            shared: shared.clone(),
        },
        Receiver { shared },
    )
}

impl Sender {
    pub fn send(self, value: usize) {
        let waker: Option<Waker> = {
            let mut guard = self.shared.lock().unwrap();
            guard.value = Some(value);
            guard.waker.take()
        };
        if let Some(w) = waker {
            w.wake();
        }
    }
}

impl Future for Receiver {
    type Output = usize;

    fn poll(self: Pin<&mut Self>, cx: &mut Context<'_>) -> Poll<usize> {
        let new_waker = cx.waker().to_owned();
        let (res, old) = {
            let mut guard = self.shared.lock().unwrap();
            if let Some(value) = guard.value {
                (Poll::Ready(value), None)
            } else {
                let old = guard.waker.replace(new_waker);
                (Poll::Pending, old)
            }
        };
        drop(old);
        res
    }
}
