#include "dbusmenuimporter.h"
#include "dbusmenutypes_p.h"
#include <QtWidgets>
#include <QtDBus>

class Exporter : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface","com.canonical.dbusmenu")
public:
    int clicked = 0;
public slots:
    uint GetLayout(int id,int,const QStringList &,DBusMenuLayoutItem &result) {
        result = {id,{},{}};
        if (!id) {
            result.children.append({1,{{"label","文件(_F)"},{"children-display","submenu"}},{}});
            result.children.append({2,{{"label","View (Beta)"},{"enabled",false}},{}});
        } else if (id==1) {
            QImage image(12,12,QImage::Format_ARGB32);
            image.fill(Qt::red);
            QBuffer png;
            png.open(QIODevice::WriteOnly);
            image.save(&png,"PNG");
            result.children.append({3,{{"label","_New"},{"icon-data",png.data()},
                                       {"icon-name","nonexistent-panel-test-icon"}},{}});
        }
        return 1;
    }
    void Event(int id,const QString &event,const QDBusVariant &,uint) {
        if (event=="clicked") clicked = id;
    }
};

int main(int argc,char **argv)
{
    QApplication app(argc,argv);
    DBusMenuTypes_register();
    auto bus = QDBusConnection::sessionBus();
    Exporter exporter;
    if (!bus.registerObject("/Example",&exporter,QDBusConnection::ExportAllSlots)) return 1;
    // Switching applications may destroy the importer before its first reply.
    { DBusMenuImporter pending(bus.baseService(),"/Example"); }
    DBusMenuImporter importer(bus.baseService(),"/Example");
    QEventLoop loop;
    QTimer::singleShot(2000,&loop,&QEventLoop::quit);
    QObject::connect(&importer,&DBusMenuImporter::menuUpdated,&loop,[&](QMenu *menu) {
        if (menu == importer.menu()) {
            auto file = importer.actionForId(1);
            auto view = importer.actionForId(2);
            if (!file || !view || file->text()!="文件" || !file->menu() ||
                view->text()!="View (Beta)" || view->isEnabled()) return;
            // This exporter deliberately omits AboutToShow.
            importer.updateMenu(file->menu());
        } else if (auto action = importer.actionForId(3)) {
            for (int scale : {1,2}) {
                const auto pixmap = action->icon().pixmap(QSize(16,16),qreal(scale));
                if (pixmap.size()!=QSize(16,16)*scale || pixmap.devicePixelRatio()!=scale) return;
            }
            action->trigger();
            QTimer::singleShot(50,&loop,&QEventLoop::quit);
        }
    });
    loop.exec();
    return exporter.clicked == 3 ? 0 : 1;
}

#include "menu.moc"
