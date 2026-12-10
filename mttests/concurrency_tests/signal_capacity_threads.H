:- export test/0.
:- import must/1, safe_destroy_queue/1, with_worker/3 from mt_test_support.
:- import thread_create/3, thread_join/2, thread_cancel/1, thread_signal/2,
           thread_property/2, thread_yield/0, thread_disable_cancel/0,
           thread_enable_cancel/0, thread_exit/1 from thread.
:- import thread_send_message/2, thread_get_message/1, thread_get_message/2,
           thread_peek_message/1, thread_take_signal/1, message_queue_create/1, message_queue_destroy/1 from mutex_xsb.

:- import xsb_flag/2, set_xsb_flag/2 from curr_sym.
:- import thread_request/9 from machine.
:- import member/2, subset/2 from basics.
