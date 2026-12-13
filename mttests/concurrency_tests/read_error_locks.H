% Parser failures must not leave stream slots locked by retired workers.
:- export test/0,test_long/0,wave/0,worker/2.
:- import run_workers/2,repeat_test/2,must/1,safe_destroy_queue/1 from mt_test_support.
:- import message_queue_create/1,thread_send_message/2,thread_get_message/2 from mutex_xsb.
:- import path_sysop/2,stream_property/2 from file_io.
:- import file_read_foe/3,file_read_fapoe/3 from xsb_read.
:- import call_cleanup/2 from standard.
