#include "layerpreviewitem.h"

#include "slicecontroller.h"

#include <QElapsedTimer>
#include <QQuickWindow>
#include <QSGFlatColorMaterial>
#include <QSGGeometryNode>
#include <QSGImageNode>
#include <QSGTexture>
#include <algorithm>
#include <cmath>
#include <span>

LayerPreviewItem::LayerPreviewItem(QQuickItem* parent) : QQuickItem(parent)
{
    setFlag(ItemHasContents);
    setAcceptedMouseButtons(Qt::LeftButton | Qt::MiddleButton | Qt::RightButton);
    if (auto* s = SliceController::instance()) {
        connect(s, &SliceController::resultChanged, this, &LayerPreviewItem::reload);
        connect(s, &SliceController::islandsChanged, this, &LayerPreviewItem::updateRings);
        connect(s, &SliceController::pickedIslandChanged, this, &LayerPreviewItem::updateRings);
        connect(s, &SliceController::islandPicked, this, &LayerPreviewItem::centreOn);
    }
}

void LayerPreviewItem::setLayerIndex(int layer)
{
    if (layer != m_layer) {
        m_layer = layer;
        emit layerIndexChanged();
        reload();
        updateRings();
    }
}

void LayerPreviewItem::reload()
{
    auto* s = SliceController::instance();
    const auto result = s ? s->result() : nullptr;
    if (!result || result->layers.empty()) {
        m_image = {};
        m_imageDirty = true;
        update();
        return;
    }
    if (result.get() != m_resultId) {
        m_resultId = result.get();
        m_plateWidthMm = result->width * result->pixelWidthMm;
        m_plateDepthMm = result->height * result->pixelDepthMm;
        emit viewChanged(); // aspect may differ
        updateRings();
    }
    QElapsedTimer t;
    t.start();
    const int layer = std::clamp(m_layer, 0, int(result->layers.size()) - 1);
    if (m_image.width() != result->width || m_image.height() != result->height) {
        m_image = QImage(result->width, result->height, QImage::Format_Grayscale8);
    }
    const auto& img = result->layers[std::size_t(layer)];
    if (m_image.bytesPerLine() == result->width) {
        img.decode(std::span<std::uint8_t>(m_image.bits(), std::size_t(m_image.sizeInBytes())));
    } else {
        std::vector<std::uint8_t> buf(std::size_t(result->width) * std::size_t(result->height));
        img.decode(buf);
        for (int y = 0; y < result->height; ++y) {
            std::copy_n(buf.data() + std::size_t(y) * std::size_t(result->width), result->width,
                        m_image.scanLine(y));
        }
    }
    m_decodeMs = double(t.nsecsElapsed()) / 1e6;
    m_imageDirty = true;
    update();
}

int LayerPreviewItem::pixelAt(int x, int y) const
{
    if (m_image.isNull() || x < 0 || y < 0 || x >= m_image.width() || y >= m_image.height()) {
        return -1;
    }
    return m_image.constScanLine(y)[x];
}

QRectF LayerPreviewItem::baseRect() const
{
    auto* s = SliceController::instance();
    const auto result = s ? s->result() : nullptr;
    double aspect = 1.6;
    if (result && result->height > 0) {
        aspect = (result->width * result->pixelWidthMm) / (result->height * result->pixelDepthMm);
    }
    const double margin = 16;
    const double w = std::max(1.0, width() - 2 * margin), h = std::max(1.0, height() - 2 * margin);
    double rw = w, rh = w / aspect;
    if (rh > h) {
        rh = h;
        rw = h * aspect;
    }
    return {(width() - rw) / 2, (height() - rh) / 2, rw, rh};
}

QRectF LayerPreviewItem::imageRect() const
{
    const QRectF b = baseRect();
    const QPointF c(width() / 2, height() / 2);
    const QPointF tl = c + (b.topLeft() - c) * m_zoom + m_pan;
    return {tl, b.size() * m_zoom};
}

void LayerPreviewItem::updateRings()
{
    m_rings.clear();
    auto* s = SliceController::instance();
    if (s && s->result()) {
        const auto& islands = s->islands();
        const auto lo = std::lower_bound(islands.begin(), islands.end(), m_layer,
                                         [](const auto& i, int layer) { return i.layer < layer; });
        for (auto it = lo; it != islands.end() && it->layer == m_layer; ++it) {
            const bool picked = int(it - islands.begin()) == s->pickedIsland();
            m_rings.push_back({it->center.x, it->center.y, std::sqrt(it->areaMm2 / M_PI), picked});
        }
    }
    update();
}

QPointF LayerPreviewItem::itemPos(double x, double y) const
{
    if (m_plateWidthMm <= 0 || m_plateDepthMm <= 0) {
        return {};
    }
    const QRectF r = imageRect();
    const double fx = (x + m_plateWidthMm / 2) / m_plateWidthMm;
    const double fy = (y + m_plateDepthMm / 2) / m_plateDepthMm;
    return {r.left() + fx * r.width(), r.bottom() - fy * r.height()}; // +Y up
}

void LayerPreviewItem::centreOn(int island)
{
    auto* s = SliceController::instance();
    if (!s || island < 0 || island >= int(s->islands().size())) {
        return;
    }
    if (m_plateWidthMm <= 0) {
        reload(); // first layer of a new result not shown yet
    }
    m_zoom = std::max(m_zoom, kIslandZoom);
    const QPointF c(width() / 2, height() / 2);
    const auto& i = s->islands()[std::size_t(island)];
    m_pan += c - itemPos(i.center.x, i.center.y);
    emit viewChanged();
    updateRings();
}

void LayerPreviewItem::navigate(double dx, double dy, double factor)
{
    const double next = std::clamp(m_zoom * factor, 0.5, 400.0);
    m_pan = m_pan * (next / m_zoom) + QPointF(dx, dy); // zoom around the centre, then pan
    m_zoom = next;
    emit viewChanged();
    update();
}

void LayerPreviewItem::fit()
{
    m_zoom = 1.0;
    m_pan = {};
    emit viewChanged();
    update();
}

QSGNode* LayerPreviewItem::updatePaintNode(QSGNode* old, UpdatePaintNodeData*)
{
    // Root: the layer image, then the island rings (others, then the picked one on top).
    if (m_image.isNull()) {
        delete old;
        return nullptr;
    }
    QSGNode* root = old;
    QSGImageNode* node = nullptr;
    if (!root) {
        root = new QSGNode;
        node = window()->createImageNode();
        node->setOwnsTexture(true);
        // Image row 0 is the plate's minimum Y: show +Y up.
        node->setTextureCoordinatesTransform(QSGImageNode::MirrorVertically);
        root->appendChildNode(node);
        for (const QColor& color : {QColor(0xff, 0x55, 0x55, 0xc0), QColor(0xff, 0xd0, 0x40)}) {
            auto* rings = new QSGGeometryNode;
            auto* geometry = new QSGGeometry(QSGGeometry::defaultAttributes_Point2D(), 0);
            geometry->setDrawingMode(QSGGeometry::DrawLines);
            geometry->setLineWidth(2);
            rings->setGeometry(geometry);
            rings->setFlag(QSGNode::OwnsGeometry);
            auto* material = new QSGFlatColorMaterial;
            material->setColor(color);
            rings->setMaterial(material);
            rings->setFlag(QSGNode::OwnsMaterial);
            root->appendChildNode(rings);
        }
        m_imageDirty = true;
    } else {
        node = static_cast<QSGImageNode*>(root->firstChild());
    }
    if (m_imageDirty) {
        node->setTexture(window()->createTextureFromImage(m_image));
        m_imageDirty = false;
    }
    const QRectF r = imageRect();
    node->setRect(r);
    const bool zoomedIn = r.width() > m_image.width();
    node->setFiltering(zoomedIn ? QSGTexture::Nearest : QSGTexture::Linear);
    node->setMipmapFiltering(QSGTexture::None);

    constexpr int kSegments = 32;
    const double pxPerMm = m_plateWidthMm > 0 ? r.width() / m_plateWidthMm : 0.0;
    auto* ringNode = static_cast<QSGGeometryNode*>(node->nextSibling());
    for (const bool picked : {false, true}) {
        int count = 0;
        for (const Ring& ring : m_rings) {
            count += ring.picked == picked ? 1 : 0;
        }
        QSGGeometry* g = ringNode->geometry();
        g->allocate(count * kSegments * 2);
        auto* v = g->vertexDataAsPoint2D();
        for (const Ring& ring : m_rings) {
            if (ring.picked != picked) {
                continue;
            }
            const QPointF c = itemPos(ring.x, ring.y);
            const double radius = std::max(kMinRingPx, ring.radiusMm * pxPerMm + 6.0) + (picked ? 3.0 : 0.0);
            for (int k = 0; k < kSegments; ++k) {
                const double a0 = 2 * M_PI * k / kSegments, a1 = 2 * M_PI * (k + 1) / kSegments;
                (v++)->set(float(c.x() + radius * std::cos(a0)), float(c.y() + radius * std::sin(a0)));
                (v++)->set(float(c.x() + radius * std::cos(a1)), float(c.y() + radius * std::sin(a1)));
            }
        }
        ringNode->markDirty(QSGNode::DirtyGeometry);
        ringNode = static_cast<QSGGeometryNode*>(ringNode->nextSibling());
    }
    return root;
}

void LayerPreviewItem::wheelEvent(QWheelEvent* e)
{
    const int delta = e->angleDelta().y();
    if (delta == 0) {
        e->ignore();
        return;
    }
    const double factor = std::pow(1.0015, delta);
    const double next = std::clamp(m_zoom * factor, 0.5, 400.0);
    const double f = next / m_zoom;
    // Keep the point under the cursor fixed: p' = c + (p - c) * f with c = cursor.
    const QPointF center(width() / 2, height() / 2);
    const QPointF cursor = e->position();
    // imageRect topLeft = center + (b - center) * zoom + pan; scale around cursor.
    m_pan = (center + m_pan - cursor) * f + cursor - center;
    m_zoom = next;
    emit viewChanged();
    update();
    e->accept();
}

void LayerPreviewItem::mousePressEvent(QMouseEvent* e)
{
    m_dragging = true;
    m_dragLast = e->position();
    forceActiveFocus();
    e->accept();
}

void LayerPreviewItem::mouseMoveEvent(QMouseEvent* e)
{
    if (!m_dragging) {
        return;
    }
    m_pan += e->position() - m_dragLast;
    m_dragLast = e->position();
    emit viewChanged();
    update();
}

void LayerPreviewItem::mouseReleaseEvent(QMouseEvent*)
{
    m_dragging = false;
}

void LayerPreviewItem::mouseDoubleClickEvent(QMouseEvent*)
{
    fit();
}

void LayerPreviewItem::geometryChange(const QRectF& n, const QRectF& o)
{
    QQuickItem::geometryChange(n, o);
    emit viewChanged();
    update();
}
