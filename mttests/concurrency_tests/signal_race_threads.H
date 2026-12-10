:- export test/0, canceller/2, observer/2.
:- import must/1, safe_destroy_queue/1, with_worker/3 from mt_test_support.
:- import parked_scope/3, cleanup_target/1, wait_gone/2, stale/1 from lifetime_threads.
:- import thread_create/3, thread_join/2, thread_cancel/1, thread_property/2,
           thread_signal/2 from thread.
:- import thread_request/9 from machine.
:- import xsb_flag/2 from curr_sym.
:- import message_queue_create/1, thread_send_message/2,
           thread_get_message/1, thread_get_message/2 from mutex_xsb.
