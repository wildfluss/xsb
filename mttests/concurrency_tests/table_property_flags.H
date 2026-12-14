% Visibility and sharing flags must not be mistaken for tabling flags.
:- export test/0,test_long/0,wave/0,worker/1.
:- import run_workers/2,repeat_test/2,must/1 from mt_test_support.
:- import term_new_mod/3,term_psc/2,psc_tabled/2 from machine.
:- import is_tabled/1 from tables.
