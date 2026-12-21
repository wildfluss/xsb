:- export test/0, test_alias/0, test_long/0, one/1, one_alias/1, worker/1.
:- import repeat_test/2, must/1 from mt_test_support.
:- import thread_create/2, thread_create/3, thread_detach/1, thread_exit/1,
          thread_cancel/1, thread_property/2, thread_yield/0 from thread.
:- import message_queue_create/1, message_queue_destroy/1,
          thread_send_message/2, thread_get_message/1,
          thread_get_message/2 from mutex_xsb.
