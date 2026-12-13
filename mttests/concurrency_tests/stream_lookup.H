:- export test/0,test_long/0,wave/0,worker/1,round/1,locked_slot/2.
:- import run_workers/2,repeat_test/2,must/1,safe_destroy_queue/1 from mt_test_support.
:- import tmpfile_open/1,file_seek/4,xsb_stream_lock/1,xsb_stream_unlock/1 from file_io.
:- import path_sysop/2,file_open/3,file_close/1 from file_io.
:- import file_read/2 from xsb_read.
