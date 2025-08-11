#周期性调度守护程序，间隔5s
#日志-/tmp/log/checkproc.log
/home/mysql/project-test/tools/cpp/procctl 5 /home/mysql/project-test/tools/cpp/checkproc /tmp/log/checkproc.log

#添加动态库路径
 export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:/home/mysql/project-test/public

#周期性调度气象数据生成程序，间隔60s
#日志-/log/idc/crtsurfdata.log
#站点参数-/home/mysql/project-test/idc/ini/01.ini
#数据存储位置-/tmp/idc/surfdata
/home/mysql/project-test/tools/cpp/procctl 60 /home/mysql/project-test/idc/cpp/crtsurfdata /home/mysql/project-test/idc/ini/01.ini /tmp/idc/surfdata /log/idc/crtsurfdata.log csv,xml,json

#周期性删除过时数据 间隔300s 判断30分钟前的.csv .json .xml文件过时
/home/mysql/project-test/tools/cpp/procctl 300 /home/mysql/project-test/tools/cpp/deletefiles /tmp/idc/surfdata *.csv,*.xml,*.json 0.02

#周期性压缩日志 间隔300s 判断30分钟前的*.log.20*
/home/mysql/project-test/tools/cpp/procctl 300 /home/mysql/project-test/tools/cpp/gzipfiles /log/idc *.log.20* 0.02

#从/tmp/idc/surfdata目录下载原始的气象观测数据文件 存放在/idcdata/surfdata目录
#文件日志/log/idc/ftpgetfiles_surfdata.log
/home/mysql/project-test/tools/cpp/procctl 30 /home/mysql/project-test/tools/cpp/ftpgetfiles /log/idc/ftpgetfiles_surfdata.log '<host>192.168.120.128:21</host><mode>1</mode><username>mysql</username><password>123456ZZ</password><remotepath>/tmp/idc/surfdata</remotepath><localpath>/idcdata/surfdata</localpath><matchname>SURF_ZH*.XML,SURF_ZH*.CSV</matchname><ptype>1</ptype><remotepathbak>/tmp/idc/surfdata</remotepathbak><okfilename>/idcdata/ftplist/ftpgetfiles_surfdata.xml</okfilename><checkmtime>true</checkmtime><timeout>80</timeout><pname>ftpgetfiles_surfdata</pname><listfilename>/idcdata/ftplist/ftpgetfiles_surfdata.list</listfilename>'

#清理/idcdata/surfdata目录中0.04天之前的文件
/home/mysql/project-test/tools/cpp/procctl 300 /home/mysql/project-test/tools/cpp/deletefiles /idcdata/surfdata "*" 0.04

#把/tmp/idc/surfdata目录的原始气象观测数据上传到/tmp/ftpputest目录
#注意 先创建号服务端的目录 /tmp/ftpputest目录
/home/mysql/project-test/tools/cpp/procctl 30 /home/mysql/project-test/tools/cpp/ftpputfiles /log/idc/ftpputfiles_surfdata.log '<host>192.168.120.128:21</host><mode>1</mode><username>mysql</username><password>123456ZZ</password><remotepath>/tmp/ftpputest</remotepath><localpath>/tmp/idc/surfdata</localpath><matchname>SURF_ZH*.JSON</matchname><ptype>1</ptype><okfilename>/idcdata/ftplist/ftpputfiles_surfdata.xml</okfilename><checkmtime>true</checkmtime><timeout>80</timeout><pname>ftpputfiles_surfdata</pname>'

#清理/tmp/ftpputest目录中0.04天之前的文件
/home/mysql/project-test/tools/cpp/procctl 300 /home/mysql/project-test/tools/cpp/deletefiles /tmp/ftpputest "*" 0.04

#把全国气象站点参数数据保存到数据库的T_ZHOBTCODE表中
#日志/log/idc/obtcodetodb.log
/home/mysql/project-test/tools/cpp/procctl 120 /home/mysql/project-test/idc/cpp/obtcodetodb /home/mysql/project-test/idc/ini/01.ini idc/idcpwd@snorcl11g_128 'Simplified Chinese_China.AL32UTF8' /log/idc/obtcodetodb.log

#把全国气象观测数据文件从/idcdata/surfdata入库到T_ZHOBTMIND表中，支持xml和csv格式
#日志/log/idc/obtmindtodb.log
/home/mysql/project-test/tools/cpp/procctl 120 /home/mysql/project-test/idc/cpp/obtmindtodb /idcdata/surfdata idc/idcpwd@snorcl11g_128 'Simplified Chinese_China.AL32UTF8' /log/idc/obtmindtodb.log

#tcp服务端程序
#日志/log/idc/fileserver.log
/home/mysql/project-test/tools/cpp/procctl 10 /home/mysql/project-test/tools/cpp/fileserver 5005 /log/idc/fileserver.log

# 把目录/tmp/ftpputest中的文件上传到/tmp/tcpputest目录中。
/home/mysql/project-test/tools/cpp/procctl 20 /home/mysql/project-test/tools/cpp/tcpputfiles /log/idc/tcpputfiles_surfdata.log "<ip>192.168.120.128</ip><port>5005</port><ptype>1</ptype><clientpath>/tmp/ftpputest</clientpath><andchild>true</andchild><matchname>*.XML,*.CSV,*.JSON</matchname><srvpath>/tmp/tcpputest</srvpath><timetvl>10</timetvl><timeout>50</timeout><pname>tcpputfiles_surfdata</pname>"

#tcp客户端下载文件
# 把目录/tmp/tcpputest中的文件下载到/tmp/tcpgetest目录中。
#要提前准备好这两个目录
#日志/log/idc/tcpgetfiles_surfdata.log
/home/mysql/project-test/tools/cpp/procctl 20 /home/mysql/project-test/tools/cpp/tcpgetfiles /log/idc/tcpgetfiles_surfdata.log "<ip>192.168.120.128</ip><port>5005</port><ptype>1</ptype><srvpath>/tmp/tcpputest</srvpath><andchild>true</andchild><matchname>*.XML,*.CSV,*.JSON</matchname><clientpath>/tmp/tcpgetest</clientpath><timetvl>10</timetvl><timeout>50</timeout><pname>tcpgetfiles_surfdata</pname>"

# 清理/tmp/tcpgetest目录中的历史数据文件。
/home/mysql/project-test/tools/cpp/procctl 300 /home/mysql/project-test/tools/cpp/deletefiles /tmp/tcpgetest "*" 0.02

# 执行/project/idc/sql/deletetable.sql脚本，删除T_ZHOBTMIND表两小时之前的数据，如果启用了数据清理程序deletetable，就不必启用这行脚本了。
/home/mysql/project-test/tools/cpp/procctl 120 /oracle/home/bin/sqlplus idc/idcpwd@snorcl11g_128 @/home/mysql/project-test/idc/sql/deletetable.sql

# 每隔1小时把T_ZHOBTCODE表中全部的数据抽取出来。
/home/mysql/project-test/tools/cpp/procctl 3600 /home/mysql/project-test/tools/cpp/dminingoracle /log/idc/dminingoracle_ZHOBTCODE.log "<connstr>idc/idcpwd@snorcl11g_128</connstr><charset>Simplified Chinese_China.AL32UTF8</charset><selectsql>select obtid,cityname,provname,lat,lon,height from T_ZHOBTCODE</selectsql><fieldstr>obtid,cityname,provname,lat,lon,height</fieldstr><fieldlen>10,30,30,10,10,10</fieldlen><bfilename>/idcdata/dmindata/ZHOBTCODE</bfilename><efilename>toidc</efilename><outpath>/idcdata/dmindata</outpath><timeout>30</timeout><pname>dminingoracle_ZHOBTCODE</pname><maxcount>1000</maxcount>"

# 每30秒从T_ZHOBTMIND表中增量抽取数据。
/home/mysql/project-test/tools/cpp/procctl 30 /home/mysql/project-test/tools/cpp/dminingoracle /log/idc/dminingoracle_ZHOBTMIND.log "<connstr>idc/idcpwd@snorcl11g_128</connstr><charset>Simplified Chinese_China.AL32UTF8</charset><selectsql>select obtid,to_char(ddatetime,'yyyymmddhh24miss'),t,p,u,wd,wf,r,vis,keyid from T_ZHOBTMIND where keyid>:1 and obtid like '5%%'</selectsql><fieldstr>obtid,ddatetime,t,p,u,wd,wf,r,vis,keyid</fieldstr><fieldlen>5,19,8,8,8,8,8,8,8,15</fieldlen><bfilename>/idcdata/dmindata/ZHOBTMIND</bfilename><efilename>togxpt</efilename><outpath>/idcdata/dmindata</outpath><starttime></starttime><incfield>keyid</incfield><incfilename>/idcdata/dmining/dminingoracle_ZHOBTMIND_togxpt.keyid</incfilename><timeout>30</timeout><pname>dminingoracle_ZHOBTMIND_togxpt</pname><maxcount>1000</maxcount><connstr1>scott/tiger@snorcl11g_128</connstr1>"

# 清理/idcdata/dmindata目录中文件，防止把空间撑满。
/home/mysql/project-test/tools/cpp/procctl 300 /home/mysql/project-test/tools/cpp/deletefiles /idcdata/dmindata "*" 0.02

# 把/idcdata/dmindata目录中的xml文件发送到/idcdata/xmltodb/vip，交给入库程序。
/home/mysql/project-test/tools/cpp/procctl 20 /home/mysql/project-test/tools/cpp/tcpputfiles /log/idc/tcpputfiles_togxpt.log "<ip>192.168.120.128</ip><port>5005</port><ptype>1</ptype><clientpath>/idcdata/dmindata</clientpath><srvpath>/idcdata/xmltodb/vip</srvpath><andchild>true</andchild><matchname>*.XML</matchname><timetvl>10</timetvl><timeout>50</timeout><pname>tcpputfiles_togxpt</pname>"

# 把/idcdata/xmltodb/vip目录中的xml文件入库到T_ZHOBTCODE1和T_ZHOBTMIND1。
/home/mysql/project-test/tools/cpp/procctl 10 /home/mysql/project-test/tools/cpp/xmltodb /log/idc/xmltodb_vip.log "<connstr>idc/idcpwd@snorcl11g_128</connstr><charset>Simplified Chinese_China.AL32UTF8</charset><inifilename>/home/mysql/project-test/idc/ini/xmltodb.xml</inifilename><xmlpath>/idcdata/xmltodb/vip</xmlpath><xmlpathbak>/idcdata/xmltodb/vipbak</xmlpathbak><xmlpatherr>/idcdata/xmltodb/viperr</xmlpatherr><timetvl>5</timetvl><timeout>50</timeout><pname>xmltodb_vip</pname>"
# 注意，观测数据源源不断的入库到T_ZHOBTMIND1中，为了防止表空间被撑满，在/project/idc/sql/deletetable.sql中要配置清理T_ZHOBTMIND1表中历史数据的脚本。

# 清理/idcdata/xmltodb/vipbak和/idcdata/xmltodb/viperr目录中文件。
/home/mysql/project-test/tools/cpp/procctl 300 /home/mysql/project-test/tools/cpp/deletefiles /idcdata/xmltodb/vipbak "*" 0.02
/home/mysql/project-test/tools/cpp/procctl 300 /home/mysql/project-test/tools/cpp/deletefiles /idcdata/xmltodb/viperr  "*" 0.02
