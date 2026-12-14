:- export run_workers/2, repeat_test/2, must/1, join_all/1, gated/4, with_worker/3, cleanup_workers/1, start_next/7, safe_destroy_queue/1, diag/4.
:- import thread_create/2, thread_join/2, thread_cancel/1 from thread.
:- import message_queue_create/1, message_queue_destroy/1,
          thread_send_message/2, thread_get_message/2 from mutex_xsb.
:- import writeln/2 from standard.
:- import flush_output/1 from file_io.
