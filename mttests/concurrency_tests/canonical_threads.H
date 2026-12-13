:- export test/0, test_long/0, worker/1, read_case/2.
:- import run_workers/2, repeat_test/2, must/1 from mt_test_support.
:- import file_read_canonical/3, term_psc/2 from machine.
:- import concat_atom/2 from string.
:- import thread_yield/0 from thread.
:- import tmpfile_open/1, file_seek/4 from file_io.
