% Stream enumeration may overlap another engine closing a file.
:- export test/0,test_long/0,wave/0,worker/1,open_close/0,inspect/0.
:- import run_workers/2,repeat_test/2,must/1 from mt_test_support.
:- import tmpfile_open/1,stream_property/2 from file_io.
