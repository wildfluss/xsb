:- export test/0,test_long/0,wave/0,worker/2.
:- import run_workers/2,repeat_test/2,must/1,safe_destroy_queue/1 from mt_test_support.
:- import stat_flag/2,stat_set_flag/2 from machine.
