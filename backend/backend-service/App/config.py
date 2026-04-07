# 基于第一份可用配置修改后的第二份配置
# MySQL所在的主机名（使用第一份的远程主机）
HOSTNAME = "101.37.126.152"  # 替换原127.0.0.1，使用第一份的远程主机IP
# MySQL监听的端口号（保持和第一份一致）
PORT = 3306  # 第一份配置中端口为3306，保持不变
# 数据库名称（使用第一份的数据库名）
DATABASE = "LLS"  #
# 连接MySQL的用户名（使用第一份的用户名）
USERNAME = "root"  # 第一份配置中用户名为root，保持一致
# 连接MySQL的密码（使用第一份的密码）
PASSWORD = "1234"  # 替换原494084186，使用第一份的1234

# MQTT配置
MQTT_HOST = "101.37.126.152"
MQTT_PORT = 1883
MQTT_USERNAME = ""
MQTT_PASSWORD = ""

# 生成正确的数据库连接URI
DB_URI = 'mysql+pymysql://{}:{}@{}:{}/{}?charset=utf8'.format(USERNAME, PASSWORD, HOSTNAME, PORT, DATABASE)
SQLALCHEMY_DATABASE_URI = DB_URI

# 密钥配置
SECRET_KEY = "your-secret-key-goes-here"

# 邮箱配置
MAIL_SERVER = "smtp.qq.com"
MAIL_USE_SSL = True
MAIL_PORT = 465
MAIL_USERNAME = "494084186@qq.com"
MAIL_PASSWORD = "dobahfezbxpxcbbe"
MAIL_DEFAULT_SENDER = "494084186@qq.com"

# 日志配置
LOG_ENABLED = True
