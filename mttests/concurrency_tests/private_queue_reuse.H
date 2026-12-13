:- export test/0, test_long/0.
:- import must/1, repeat_test/2, safe_destroy_queue/1 from mt_test_support.
:- import thread_create/2, thread_join/2, thread_signal/2 from thread.
:- import message_queue_create/1,
          thread_send_message/2, thread_get_message/2, thread_peek_message/2
          from mutex_xsb.
:- import xsb_flag/2, set_xsb_flag/2 from curr_sym.
:- import thread_request/9 from machine.
