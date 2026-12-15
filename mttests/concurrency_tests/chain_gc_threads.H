:- export test/0, test_long/0, test_mt/0, attv_test/0, worker/2,
          cleanup_counting/3, chain_handler/2.
:- import run_workers/2, repeat_test/2, must/1 from mt_test_support.
:- import xsb_flag/2 from curr_sym.
:- import message_queue_create/1, message_queue_create/2, message_queue_destroy/1,
          thread_send_message/2, thread_get_message/2 from mutex_xsb.
:- import put_attr/3, install_verify_attribute_handler/5,
          gc_heap/0, xwam_state/2 from machine.
:- import findall/3 from setof.
:- import flush_output/0 from file_io.
