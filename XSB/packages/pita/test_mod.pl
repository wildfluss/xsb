
:-[pita].

test_mod:-
  load('examples/al.pl'),
  load('examples/calls.pl'),
  writeln(prob(calls:calls(john),'P')),
  writeln('P should be 0.506'),
  write('P is '),
  prob(calls:calls(john),P),
  writeln(P),
  writeln(prob(al:alarm,'P')),
  writeln('P should be 0.58'),
  write('P is '),
  prob(al:alarm,P2),
  writeln(P2),
  writeln(prob(calls:calls(john),calls:calls(mary),'P')),
  writeln('P should be 0.74189723'),
  write('P is '),
  prob(calls:calls(john),calls:calls(may),P0),
  writeln(P0),
  writeln(prob(al:burglary,calls:calls(john),'P')),
  writeln('P should be 0.93241107'),
  write('P is '),  
  prob(al:burglary,calls:calls(john),P1),
  writeln(P1).