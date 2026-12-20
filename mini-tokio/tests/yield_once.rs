use mini_tokio::YieldOnce;
use std::future::Future;
use std::pin::Pin;
use std::sync::Arc;
use std::sync::atomic::{AtomicBool, Ordering};
use std::task::{Context, Poll, Wake, Waker};

#[derive(Default)]
struct WakeFlag(AtomicBool);

impl Wake for WakeFlag {
    fn wake(self: Arc<Self>) {
        self.0.store(true, Ordering::Relaxed);
    }
}

#[test]
fn yields_once_and_requests_another_poll() {
    let flag = Arc::new(WakeFlag::default());
    let waker = Waker::from(flag.clone());
    let mut cx = Context::from_waker(&waker);
    let mut future = YieldOnce::new();

    assert_eq!(Pin::new(&mut future).poll(&mut cx), Poll::Pending);
    assert!(flag.0.load(Ordering::Relaxed), "No wake request");
    assert_eq!(Pin::new(&mut future).poll(&mut cx), Poll::Ready(()));
}
