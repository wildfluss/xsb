% New engines have no private clause storage until their first assertion.
:- export test/0,test_long/0,wave/0,worker/1,cancelled_worker/2,cancel_and_join/2.
:- import run_workers/2,repeat_test/2,must/1,with_worker/3,safe_destroy_queue/1 from mt_test_support.
:- import dynamic_pred_has_clauses/2 from assert.
:- import abolish_table_subgoals/1 from tables.
:- import (table)/1 from standard.

:- import thread_cancel/1,thread_join/2 from thread.
:- import message_queue_create/1,thread_send_message/2,thread_get_message/2 from mutex_xsb.
:- import call_cleanup/2 from standard.
