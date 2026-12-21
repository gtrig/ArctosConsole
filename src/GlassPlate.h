#pragma once

#include <QColor>
#include <QImage>
#include <QQuickPaintedItem>
#include <QString>
#include <QVector>

// Cached drawer plate: figured frost, polished clear glass, thick-glass
// refraction, water ripple, or CRT scanlines over the drawer background.
class GlassPlate : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(QString kind READ kind WRITE setKind NOTIFY plateChanged)
    Q_PROPERTY(QColor fillColor READ fillColor WRITE setFillColor NOTIFY plateChanged)
    Q_PROPERTY(QString imagePath READ imagePath WRITE setImagePath NOTIFY plateChanged)
    Q_PROPERTY(bool imageMode READ imageMode WRITE setImageMode NOTIFY plateChanged)
    Q_PROPERTY(qreal strength READ strength WRITE setStrength NOTIFY plateChanged)

public:
    explicit GlassPlate(QQuickItem *parent = nullptr);

    QString kind() const { return m_kind; }
    QColor fillColor() const { return m_fillColor; }
    QString imagePath() const { return m_imagePath; }
    bool imageMode() const { return m_imageMode; }
    qreal strength() const { return m_strength; }

    void setKind(const QString &kind);
    void setFillColor(const QColor &color);
    void setImagePath(const QString &path);
    void setImageMode(bool enabled);
    void setStrength(qreal strength);

    void paint(QPainter *painter) override;

signals:
    void plateChanged();

protected:
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;

private:
    bool clearKind() const { return m_kind == QLatin1String("clear"); }
    bool needsHeight() const;
    void invalidateHeight();
    void invalidatePlate();
    void rebuildIfNeeded();
    void ensureHeight(int width, int height, qreal dpr);
    QImage buildPlate(int width, int height, qreal dpr) const;
    QImage buildFrosted(const QImage &plate, int width, int height, qreal dpr) const;
    QImage buildClear(const QImage &plate, int width, int height, qreal dpr) const;
    QImage buildRefraction(const QImage &plate, int width, int height, qreal dpr) const;
    QImage buildRipple(const QImage &plate, int width, int height, qreal dpr) const;
    QImage buildScanlines(const QImage &plate, int width, int height, qreal dpr) const;
    QImage loadCoverImage(int width, int height) const;

    QString m_kind = QStringLiteral("frosted");
    QColor m_fillColor{26, 27, 38};
    QString m_imagePath;
    bool m_imageMode = false;
    qreal m_strength = 0.6;

    QVector<float> m_height;
    int m_heightW = 0;
    int m_heightH = 0;
    qreal m_heightDpr = 0;
    QString m_heightKind;

    QImage m_cache;
    bool m_dirty = true;
};
