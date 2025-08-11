#开发框架头文件路径
PUBINCL =-I/home/mysql/project-test/public -I/home/mysql/project-test/public/db/oracle

#开发框架cpp文件名
PUBCPP=/home/mysql/project-test/public/public.cpp

ORAINCL=-I/oracle/home/rdbms/public

ORALIB=-L/oracle/home/lib

ORALIBS=-lclntsh

#编译参数
CFLAGS=-g 
all:crtsurfdata obtcodetodb obtmindtodb

crtsurfdata:crtsurfdata.cpp /home/mysql/project-test/public/public.cpp
	g++ $(CFLAGS) -o crtsurfdata crtsurfdata.cpp $(PUBINCL) $(PUBCPP)
	cp -f crtsurfdata ../bin/.

obtcodetodb:obtcodetodb.cpp /home/mysql/project-test/public/public.cpp /home/mysql/project-test/public/db/oracle/_ooci.cpp /home/mysql/project-test/public/db/oracle/_ooci.h
	g++ $(CFLAGS) -o obtcodetodb obtcodetodb.cpp /home/mysql/project-test/public/db/oracle/_ooci.cpp $(PUBINCL) $(PUBCPP) $(ORAINCL) $(ORALIB) $(ORALIBS)
	cp -f obtcodetodb ../bin/.

obtmindtodb:obtmindtodb.cpp /home/mysql/project-test/public/public.cpp /home/mysql/project-test/public/db/oracle/_ooci.cpp /home/mysql/project-test/public/db/oracle/_ooci.h
	g++ $(CFLAGS) -o obtmindtodb obtmindtodb.cpp /home/mysql/project-test/public/db/oracle/_ooci.cpp $(PUBINCL) $(PUBCPP) $(ORAINCL) $(ORALIB) $(ORALIBS)
	cp -f obtmindtodb ../bin/.

clean:
	rm -f crtsurfdata obtcodetodb obtmindtodb