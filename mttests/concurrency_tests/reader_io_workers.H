:- export test/1, process_worker/2, process_round/2, file_worker/1, file_round/1,
          dcg_worker/1, dcg_round/1, intern_worker/1, intern_round/1.
:- import run_workers/2, repeat_test/2, must/1 from mt_test_support.
:- import thread_yield/0 from thread.
:- import concat_atom/2 from string.
:- import process_control/2, spawn_process/5 from shell.
:- import tmpfile_open/1 from file_io.
:- import intern_term/2 from machine.
