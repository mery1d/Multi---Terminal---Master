from flask_sqlalchemy import SQLAlchemy
from flask_migrate import Migrate
from flask_restful import Api
from flask_mail import Mail

db = SQLAlchemy()
migrate = Migrate()
api = Api()
mail = Mail()

def init_exts(app):
    db.init_app(app)
    migrate.init_app(app, db=db)
    api.init_app(app)
    mail.init_app(app)
    
    # 初始化MQTT服务
    from App.Mqtt.mqtt_ext import init_mqtt
    init_mqtt(app)
