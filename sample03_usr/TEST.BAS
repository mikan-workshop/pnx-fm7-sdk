
10 CLEAR ,&H5FFF
20 LOADM "TESTPROG"
30 DEF USR0=&H6000
40 V% = 123
50 R% = USR0(V%)
60 PRINT "INT : IN="; V%; " -> OUT="; R%
70 T$ = "................"
80 R$ = USR0(T$)
90 PRINT "STR : OUT=["; R$; "]"
100 END
