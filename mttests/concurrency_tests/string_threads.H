:- export test/0, test_long/0, worker/1, check/2.
:- import run_workers/2, repeat_test/2, must/1 from mt_test_support.
:- import str_cat/3, str_match/5, substring/4, string_substitute/4 from string.
:- import thread_yield/0 from thread.
