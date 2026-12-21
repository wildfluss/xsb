:- export test/0,test_long/0,wave/0,coordinate/2,worker/3.
:- import run_workers/2,repeat_test/2,must/1,with_worker/3,safe_destroy_queue/1 from mt_test_support.
:- import push_loaded_file/2,pop_loaded_file/1,current_loaded_file/1 from consult.
:- import concat_atom/2,str_sub/2 from string.
