:- export test/0, test_process_resources/0, live_owned/1, test_long/0, wave/1, owned_wave/1, worker/4, cleanup/0,
          injected/1, warm_owned/0, duplicate/2, missing/0, malformed/0, improper/0.
:- import must/1, repeat_test/2, cleanup_workers/1 from mt_test_support.
:- import thread_create/2, thread_join/2 from thread.
:- import concat_atom/2 from string.
:- import socket_request/7, thread_request/9 from machine.
:- import message_queue_create/1, message_queue_destroy/1, thread_get_message/2,
          thread_send_message/2, thread_peek_message/2 from mutex_xsb.
:- import socket/2, socket_bind/3, socket_listen/3, socket_close/2,
          socket_set_select/4, socket_select/6, socket_select_destroy/1 from socket.
