#pragma once
#include <QString>
#include <QDateTime>

class Notification{
    public:
        enum class NotificationType{
            RENTAL_ENDING,
            INSPECTION,
            ACCIDENT,
            MALFUNCTION,
            NEW_RENTAL
        };
        enum class Entity{
            VEHICLE,
            CUSTOMER,
            RENTAL
        };
        Notification() = default;
        Notification(int id, NotificationType type, QString title, QString message, int entity_id, Entity entity, bool is_read, QDateTime created_at): m_id(id), m_type(type), m_title(title), m_message(message), m_entity_id(entity_id), m_entity(entity), m_is_read(is_read), m_created_at(created_at){}
        ~Notification() = default;

        const int id() {return m_id;}
        const NotificationType type() {return m_type;}
        const QString title() {return m_title;}
        const QString message() {return m_message;}
        const int entity_id() {return m_entity_id;}
        const Entity entity() {return m_entity;}
        const bool is_read() {return m_is_read;}
        const QDateTime created_at() {return m_created_at;}

        void setId(int id){m_id = id;}

    private:
        int m_id;
        NotificationType m_type;
        QString m_title;
        QString m_message;
        int m_entity_id;
        Entity m_entity;
        bool m_is_read;
        QDateTime m_created_at;
};