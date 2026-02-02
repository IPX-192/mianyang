#include "CLog.h"

#include <QDir>
#include <QFile>
#include <QApplication>
#include "glog/logging.h"

CLog*  CLog::m_PInstence = nullptr;
QMutex CLog::m_InsMutex;

// 使用此日志接口，普通文本需要使用 qInfo() << u8"这是条日志"; 否则可能乱码
CLog::CLog()
{
    // 设置默认日志路径
#ifdef Q_OS_ANDROID
    m_Path = "/sdcard//" + QCoreApplication::applicationName().replace("lib", "").replace(".so", "").replace("_armeabi-v7a", "").replace("_arm64-v8a", "").replace("_x86", "").replace("_x86_64", "").toStdString() + "//";
#endif
    m_Path += "Log_Files//";
    // 初始化日志模块
    initialize();	
    qInstallMessageHandler(CLog::qLogOutputProxy);
}

CLog::~CLog()
{
    google::ShutdownGoogleLogging();
}

void CLog::qLogOutputProxy(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    //instLog;
    string sourceInfo = QString("[%1 %2] ").arg(context.file).arg(context.line).toStdString();
    switch (type) {
        case QtDebugMsg:
            LOG(INFO) << sourceInfo << msg.toUtf8().constData();
            break;
        case QtInfoMsg:
            LOG(INFO) << sourceInfo << msg.toUtf8().constData();
            break;
        case QtWarningMsg:
            LOG(WARNING) << sourceInfo << msg.toUtf8().constData();
            break;
        case QtCriticalMsg:
            LOG(ERROR) << sourceInfo << msg.toUtf8().constData();
            break;
        case QtFatalMsg:
            LOG(FATAL) << sourceInfo << msg.toUtf8().constData();
    }
}

void CLog::initialize()
{
    QDir dir;
    if(!dir.exists(m_Path.c_str()))
    {
        if(!dir.mkpath(m_Path.c_str()))
        {
            qDebug()<<"path does not exist!!!!!";
            m_Be_Initialize = false;
            return;
        }
    }
    checkLogFileCount(QString::fromStdString(m_Path));

    //获取启动程序名称，初始化glog
    QString sNameOfProgram = QApplication::applicationName();
#ifdef Q_OS_ANDROID
    sNameOfProgram = sNameOfProgram.replace("lib", "").replace(".so", "").replace("_armeabi-v7a", "").replace("_arm64-v8a", "").replace("_x86", "").replace("_x86_64", "");
#endif
    google::InitGoogleLogging(sNameOfProgram.toStdString().c_str());

    //是否将所有日志输出到stderr，而非文件.
    FLAGS_logtostderr = false;

    //在stderr输出所有级别日志
    FLAGS_stderrthreshold = 0;

    //设置日志路径
    FLAGS_log_dir = m_Path.c_str();

    //设置日志最大大小
    FLAGS_max_log_size =  static_cast<google::int32>(m_Max_Size);

    //磁盘满后是否停写
    FLAGS_stop_logging_if_full_disk = true;

    //设置按等级区分log文件
    FLAGS_servitysinglelog = true;

    //标识该类已被初始化
    m_Be_Initialize = true;

    //不分级输出日志文件
    string destDir = m_Path + sNameOfProgram.toStdString() + "-";

    //设置 google::FATAL 级别的日志存储路径和文件名前缀
    google::SetLogDestination(google::GLOG_FATAL, destDir.data());

    //设置 google::ERROR 级别的日志存储路径和文件名前缀
    google::SetLogDestination(google::GLOG_ERROR,destDir.data() );

    //设置 google::WARNING 级别的日志存储路径和文件名前缀
    google::SetLogDestination(google::GLOG_WARNING,destDir.data() );

    //设置 google::INFO 级别的日志存储路径和文件名前缀
    google::SetLogDestination(google::GLOG_INFO,destDir.data());

    //设置文件名扩展，此处科自由添加自己需要的扩展名
    google::SetLogFilenameExtension("Tme-");

    //缓冲日志输出，默认为30秒，此处改为立即输出
    FLAGS_logbufsecs = 0;
}

void CLog::set_Log_Path(const string &path)
{
    m_Path = path;
}

void CLog::set_Max_Log_Size(unsigned int size)
{
    m_Max_Size = size;
}

void CLog::set_Max_Log_Count(unsigned int count)
{
    m_Max_Count = count;
}

void CLog::set_Log_File(const string &file_Name)
{
    m_File = file_Name;
}

void CLog::log_Info(const string &info)
{
    if(!m_Be_Initialize)
    {
        return;
    }

    LOG(INFO) << info;
}

void CLog::log_Warring(const string &warring)
{
    if(!m_Be_Initialize)
    {
        return;
    }

    LOG(WARNING) << warring;
}

void CLog::log_Error(const string &error)
{
    if(!m_Be_Initialize)
    {
        return;
    }
    LOG(ERROR) << error;
}

void CLog::log_Fatal(const string &fatal)
{
    if(!m_Be_Initialize)
    {
        return;
    }
    LOG(FATAL) << fatal;
}

void CLog::checkLogFileCount(const QString &logFilePath)
{
    int count = getLogFileCount(logFilePath);
    if( count > m_Max_Count)
    {
        deleteLogFile();
    }
}

int CLog::getLogFileCount(const QString &logFilePath)
{
    //判断路径是否存在
    QDir dir (logFilePath);
    if(!dir.exists())
    {
        qDebug()<<"Checked file path does not exist!";
    }

    //通过文件类型来过滤
    QStringList filter;
    filter<<"*.log";

    dir.setNameFilters(filter);
    dir.setFilter( QDir::Files | QDir::Hidden | QDir::NoSymLinks);
    dir.setSorting( QDir::Time | QDir::Reversed );    //按照时间排序

    QFileInfoList folder_List = dir.entryInfoList();

    for( int i=0 ; i<folder_List.size(); i++ )
    {
        QString log_File_Name = folder_List.at(i).absoluteFilePath();
        m_LogFile_Name_List.append(log_File_Name);
    }

    int log_File_Count = m_LogFile_Name_List.size();

    return log_File_Count;
}

void CLog::deleteLogFile()
{
    QString needDeleteFileName;
    int tempDateString;
    int index = 0;

    QList<QString>::iterator iter = m_LogFile_Name_List.begin();
    QString firstLogFileName = *iter;

    int fristLogFileDate = getLogFileDate(firstLogFileName);

    for( ; iter!=m_LogFile_Name_List.end(); ++iter)
    {
        tempDateString = getLogFileDate(*iter);

        if(fristLogFileDate > tempDateString)
        {
            fristLogFileDate = tempDateString;
            ++index;
        }
    }

    needDeleteFileName = m_LogFile_Name_List[index];
    QFile delFile(needDeleteFileName);
    if(delFile.exists())
    {
        delFile.remove();
    }
}

int CLog::getLogFileDate(const QString &fileName)
{
    int dashPos, pointPos, lengthOfDate, date;
    QString dateStr;

    dashPos = fileName.lastIndexOf('-');
    pointPos = fileName.lastIndexOf('.');
    lengthOfDate = pointPos - dashPos;
    dateStr = fileName.mid(dashPos+1, lengthOfDate-1);
    date = dateStr.toInt();

    return date;
}

CLog* CLog::create_Instence()
{
    if( CLog::m_PInstence == nullptr )
    {

        CLog::m_InsMutex.lock();
        if(!CLog::m_PInstence)
        {
            CLog::m_PInstence = new CLog;
        }
        CLog::m_InsMutex.unlock();
    }

    return CLog::m_PInstence;
}

void CLog::release_Log()
{
    if(!CLog::m_PInstence)
    {

        CLog::m_InsMutex.lock();
        delete CLog::m_PInstence;
        CLog::m_PInstence = nullptr;
        CLog::m_InsMutex.unlock();
    }
}
