#定义用到的头文件路径


all:libpublic.a libpublic.so libftp.a libftp.so

libpublic.a:public.cpp public.h
	g++ -c -o libpublic.a public.cpp

libpublic.so:public.cpp public.h
	g++ -fPIC -shared -o libpublic.so public.cpp

libftp.a:ftplib.c ftplib.h _ftp.cpp _ftp.h
	gcc -c -o libftp.a ftplib.c

libftp.so:ftplib.c ftplib.h _ftp.cpp _ftp.h
	gcc -fPIC -shared -o libftp.so ftplib.c

clean:
	rm -f libpublic.a libpublic.so libftp.a libftp.so