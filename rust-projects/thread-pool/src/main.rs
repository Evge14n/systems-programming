use std::sync::atomic::{AtomicUsize, Ordering};
use std::sync::Arc;
use std::thread;
use std::time::Duration;

use threadpool::ThreadPool;

fn main() {
    let pool = ThreadPool::new(4);
    let completed = Arc::new(AtomicUsize::new(0));

    for i in 0..20 {
        let completed = Arc::clone(&completed);
        pool.execute(move || {
            thread::sleep(Duration::from_millis(50));
            println!(
                "Task {:>2} done on {:?}",
                i,
                thread::current().id()
            );
            completed.fetch_add(1, Ordering::SeqCst);
        });
    }

    drop(pool);

    println!(
        "\nAll {} tasks completed.",
        completed.load(Ordering::SeqCst)
    );
}
