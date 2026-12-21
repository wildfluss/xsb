:- export test/0,test_long/0,wave/0,worker/1.
:- import run_workers/2,repeat_test/2,must/1 from mt_test_support.
:- import compile/1 from consult.
:- import unset_preprocessing_done/0,enqueue_preprocessor/1,
          dequeue_preprocessor/2 from parse.
