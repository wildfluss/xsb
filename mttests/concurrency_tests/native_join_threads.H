:- export test/0, joined/0.
:- import repeat_test/2, must/1 from mt_test_support.
:- import thread_create/2, thread_join/2, thread_cancel/1, thread_yield/0 from thread.
:- import flush_output/0 from file_io.
:- import file_exists/1 from standard.
