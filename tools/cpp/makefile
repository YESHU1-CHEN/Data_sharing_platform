PUBINCL=-I//home/mysql/project-test/public 

PUBCPP=/home/mysql/project-test/public/public.cpp 

ORAINCL=-I/oracle/home/rdbms/public

ORALIB=-L/oracle/home/lib

ORALIBS=-lclntsh

CFLAGS=-g

all:procctl checkproc deletefiles gzipfiles ftpgetfiles ftpputfiles tcpputfiles fileserver tcpgetfiles /home/mysql/project-test/public/public.cpp dminingoracle xmltodb deletetable migratetable syncinc syncref

procctl:procctl.cpp
	g++ -g -o procctl procctl.cpp
	cp -f procctl ../bin/.

checkproc:checkproc.cpp /home/mysql/project-test/public/public.cpp
	g++ $(CFLAGS) -o checkproc checkproc.cpp $(PUBINCL) $(PUBCPP)
	cp -f checkproc ../bin/.

deletefiles:deletefiles.cpp /home/mysql/project-test/public/public.cpp
	g++ $(CFLAGS) -o deletefiles deletefiles.cpp $(PUBINCL) $(PUBCPP)
	cp -f deletefiles ../bin/.

gzipfiles:gzipfiles.cpp /home/mysql/project-test/public/public.cpp
	g++ $(CFLAGS) -o gzipfiles gzipfiles.cpp $(PUBINCL) $(PUBCPP)
	cp -f gzipfiles ../bin/.

ftpgetfiles:ftpgetfiles.cpp /home/mysql/project-test/public/public.cpp
	g++ $(CFLAGS) -o ftpgetfiles ftpgetfiles.cpp $(PUBINCL) $(PUBCPP) /home/mysql/project-test/public/_ftp.cpp -lftp -L /home/mysql/project-test/public
	cp -f ftpgetfiles ../bin/.

ftpputfiles:ftpputfiles.cpp /home/mysql/project-test/public/public.cpp
	g++ $(CFLAGS) -o ftpputfiles ftpputfiles.cpp $(PUBINCL) $(PUBCPP) /home/mysql/project-test/public/_ftp.cpp -lftp -L /home/mysql/project-test/public
	cp -f ftpputfiles ../bin/.

fileserver:fileserver.cpp /home/mysql/project-test/public/public.cpp
	g++ $(CFLAGS) -o fileserver fileserver.cpp $(PUBINCL) $(PUBCPP)
	cp -f fileserver ../bin/.

tcpputfiles:tcpputfiles.cpp /home/mysql/project-test/public/public.cpp
	g++ $(CFLAGS) -o tcpputfiles tcpputfiles.cpp $(PUBINCL) $(PUBCPP)
	cp -f tcpputfiles ../bin/.

tcpgetfiles:tcpgetfiles.cpp /home/mysql/project-test/public/public.cpp
	g++ $(CFLAGS) -o tcpgetfiles tcpgetfiles.cpp $(PUBINCL) $(PUBCPP)
	cp -f tcpgetfiles ../bin/.

dminingoracle:dminingoracle.cpp /home/mysql/project-test/public/db/oracle/_ooci.cpp /home/mysql/project-test/public/db/oracle/_ooci.h
	g++ $(CFLAGS) -o dminingoracle dminingoracle.cpp  $(PUBINCL) $(PUBCPP) $(ORAINCL) $(ORALIB) $(ORALIBS) -I/home/mysql/project-test/public/db/oracle /home/mysql/project-test/public/db/oracle/_ooci.cpp
	cp -f dminingoracle ../bin/.

xmltodb:xmltodb.cpp /home/mysql/project-test/public/db/oracle/_ooci.cpp /home/mysql/project-test/public/db/oracle/_ooci.h /home/mysql/project-test/tools/cpp/_tools.h /home/mysql/project-test/tools/cpp/_tools.cpp
	g++ $(CFLAGS) -o xmltodb xmltodb.cpp  $(PUBINCL) $(PUBCPP) $(ORAINCL) $(ORALIB) $(ORALIBS) -I/home/mysql/project-test/public/db/oracle /home/mysql/project-test/public/db/oracle/_ooci.cpp -I/home/mysql/project-test/tools/cpp /home/mysql/project-test/tools/cpp/_tools.cpp
	cp -f xmltodb ../bin/.

deletetable:/home/mysql/project-test/public/db/oracle/_ooci.cpp /home/mysql/project-test/public/db/oracle/_ooci.h /home/mysql/project-test/tools/cpp/deletetable.cpp
	g++ $(CFLAGS) -o deletetable deletetable.cpp  $(PUBINCL) $(PUBCPP) $(ORAINCL) $(ORALIB) $(ORALIBS) -I/home/mysql/project-test/public/db/oracle /home/mysql/project-test/public/db/oracle/_ooci.cpp 
	cp -f deletetable ../bin/.

migratetable:migratetable.cpp /home/mysql/project-test/public/db/oracle/_ooci.cpp /home/mysql/project-test/public/db/oracle/_ooci.h /home/mysql/project-test/tools/cpp/_tools.h /home/mysql/project-test/tools/cpp/_tools.cpp
	g++ $(CFLAGS) -o migratetable migratetable.cpp  $(PUBINCL) $(PUBCPP) $(ORAINCL) $(ORALIB) $(ORALIBS) -I/home/mysql/project-test/public/db/oracle /home/mysql/project-test/public/db/oracle/_ooci.cpp -I/home/mysql/project-test/tools/cpp /home/mysql/project-test/tools/cpp/_tools.cpp
	cp -f migratetable ../bin/.

syncinc:syncinc.cpp /home/mysql/project-test/public/db/oracle/_ooci.cpp /home/mysql/project-test/public/db/oracle/_ooci.h /home/mysql/project-test/tools/cpp/_tools.h /home/mysql/project-test/tools/cpp/_tools.cpp
	g++ $(CFLAGS) -o syncinc syncinc.cpp  $(PUBINCL) $(PUBCPP) $(ORAINCL) $(ORALIB) $(ORALIBS) -I/home/mysql/project-test/public/db/oracle /home/mysql/project-test/public/db/oracle/_ooci.cpp -I/home/mysql/project-test/tools/cpp /home/mysql/project-test/tools/cpp/_tools.cpp
	cp -f syncinc ../bin/.

syncref:syncref.cpp /home/mysql/project-test/public/db/oracle/_ooci.cpp /home/mysql/project-test/public/db/oracle/_ooci.h /home/mysql/project-test/tools/cpp/_tools.h /home/mysql/project-test/tools/cpp/_tools.cpp
	g++ $(CFLAGS) -o syncref syncref.cpp  $(PUBINCL) $(PUBCPP) $(ORAINCL) $(ORALIB) $(ORALIBS) -I/home/mysql/project-test/public/db/oracle /home/mysql/project-test/public/db/oracle/_ooci.cpp -I/home/mysql/project-test/tools/cpp /home/mysql/project-test/tools/cpp/_tools.cpp
	cp -f syncinc ../bin/.

clean:
	rm -rf procctl checkproc deletefiles gzipfiles ftpgetfiles 	ftpputfiles tcpputfiles fileserver tcpgetfiles dminingoracle xmltodb deletetable migratetable syncinc syncref
