:- export test/0,test_long/0,cases/0,wave/1,with_release/2,with_results/3,
          owner_ready/5,caller_ready/6,other_ready/6,finish/5,
          load_owner/2,late_call/3,unrelated/1,abandon_scope_case/0,
          abandon_scope/1,after_abandon/1.
:- import with_worker/3,repeat_test/2,must/1,safe_destroy_queue/1 from mt_test_support.
:- import load_object_file/3 from loader.
:- import thread_join/2,thread_cancel/1,thread_sleep/1,thread_exit/1 from thread.
:- import psc_insertmod/3,psc_ep/2,term_new_mod/3,call0/1 from machine.
:- import message_queue_create/1,thread_send_message/2,thread_get_message/2,
          thread_peek_message/2 from mutex_xsb.
