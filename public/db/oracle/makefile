

ORAINCL=-I$(ORACLE_HOME)/rdbms/public

ORALIB=-L$(ORACLE_HOME)/lib

ORALIBS=-lclntsh

CFLAGS=-g -Wall -Wno-write-strings

all:demo01 demo02

demo01:demo01.cpp _ooci.cpp _ooci.h
	g++ $(CFLAGS) -o demo01 demo01.cpp /home/mysql/project-test/public/db/oracle/_ooci.cpp $(ORAINCL) $(ORALIB) $(ORALIBS)


demo02:demo02.cpp _ooci.cpp _ooci.h
	g++ $(CFLAGS) -o demo02 demo02.cpp /home/mysql/project-test/public/db/oracle/_ooci.cpp $(ORAINCL) $(ORALIB) $(ORALIBS)

clean:
	rm -rf demo01 demo02