
10 CLEAR ,&H5FFF
20 LOADM "TESTPROG"
30 AD = &H6000
40 V% = 234
50 T$ = "................"
60 PRINT "BEFORE: V%="; V%; " T$=["; T$; "]"
70 CALL AD(V%, T$)
80 PRINT "AFTER : V%="; V%; " T$=["; T$; "]"
90 END
