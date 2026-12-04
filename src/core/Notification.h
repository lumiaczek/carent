#pragma once
#include <array>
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
        Notification(int id, NotificationType type, QString title, QString message, int entity_id, Entity entity, bool is_read, QDateTime created_at)
            : m_id(id),
              m_type(type),
              m_title(title),
              m_message(message),
              m_entity_id(entity_id),
              m_entity(entity),
              m_is_read(is_read),
              m_created_at(created_at) {}


        int id() const {return m_id;}
        NotificationType type() const {return m_type;}
        QString title() const {return m_title;}
        QString message() const {return m_message;}
        int entity_id() const {return m_entity_id;}
        Entity entity() const {return m_entity;}
        bool is_read() const {return m_is_read;}
        QDateTime created_at() const {return m_created_at;}

        void setId(int id){m_id = id;}

    private:
        int m_id = 0;
        NotificationType m_type = NotificationType::NEW_RENTAL;
        QString m_title;
        QString m_message;
        Entity m_entity;
        int m_entity_id;
        bool m_is_read = false;
        QDateTime m_created_at;
};