:- export test/0, test_long/0, round/0, wait_socket/3, independent/3, cancelled_wait/2.
:- import repeat_test/2, must/1, join_all/1 from mt_test_support.
:- import thread_create/2, thread_join/2, thread_cancel/1 from thread.
:- import message_queue_create/1, message_queue_destroy/1,
          thread_send_message/2, thread_get_message/2 from mutex_xsb.
:- import socket/2, socket_bind/3, socket_listen/3, socket_close/2,
          socket_set_select/4, socket_select/6, socket_select_destroy/1 from socket.
