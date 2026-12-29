:- export test/0, test_long/0, test_unify_depth/0, test_mixed_modes/0,
          worker/1, mixed_mode_thread/1.
:- import run_workers/2, repeat_test/2, must/1 from mt_test_support.
:- import put_attr/3, get_attr/3, intern_term/2, gc_heap/0, expand_heap/0 from machine.
:- import length/2, copy_term/2 from basics.
:- import thread_send_message/1, thread_get_message/1 from mutex_xsb.
:- import thread_yield/0 from thread.
:- import abolish_table_pred/1 from tables.
:- import xsb_flag/2, set_xsb_flag/2 from curr_sym.
