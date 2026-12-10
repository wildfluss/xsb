:- export parked_scope/3, parked_body/4, parked/1, target/1, signal_seen/1,
          stale/1, wait_gone/2, cleanup_target/1.
:- import must/1, with_worker/3, cleanup_workers/1, diag/4 from mt_test_support.
:- import thread_cancel/1, thread_exit/1, thread_join/2, thread_property/2,
          thread_signal/2, thread_yield/0 from thread.
:- import thread_get_message/1, thread_get_message/2, thread_send_message/2 from mutex_xsb.
:- import thread_request/9 from machine.
