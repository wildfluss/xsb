:- export must/1, repeat_test/2, with_worker/3, cleanup_workers/1, safe_destroy_queue/1, diag/4.
:- import thread_create/2, thread_join/2, thread_cancel/1 from thread.
:- import message_queue_destroy/1 from mutex_xsb.
:- import writeln/2 from standard.
:- import flush_output/1 from file_io.
