#强制终止所有的调度程序
killall -9 procctl

#尝试终止所有程序
killall crtsurfdata deletefiles gzipfiles ftpgetfiles ftpputfiles obtcodetodb obtmindtodb fileserver tcpgetfiles tcpputfiles dminingoracle xmltodb

sleep 5

#强制终止程序
killall -9 crtsurfdata deletefiles gzipfiles ftpgetfiles ftpputfiles obtcodetodb obtmindtodb fileserver tcpgetfiles tcpputfiles dminingoracle xmltodb

