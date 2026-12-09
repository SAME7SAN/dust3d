// ============================================================
// Dust3D - Dust3D Dust3D - skeleton_graphics_widget.cc
// التعديل الأول فقط: Add من كرة مختارة + وراثة العمق
// استبدل دالة mousePress كاملة بهذه النسخة، ولا تلمس أي دالة أخرى
// ============================================================

bool SkeletonGraphicsWidget::mousePress(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        if (Document::EditMode::Add == m_document->editMode) {
            if (m_cursorNodeItem->isVisible()) {
                // 1) لو ضغطت على كرة موجودة وانت في وضع Add -> وصّل فقط، لا تضف كرة
                if (m_addFromNodeItem) {
                    if (m_hoveredNodeItem && m_addFromNodeItem && m_hoveredNodeItem != m_addFromNodeItem && m_hoveredNodeItem->profile() == m_addFromNodeItem->profile() && !m_document->findEdgeByNodes(m_addFromNodeItem->id(), m_hoveredNodeItem->id()) && m_document->isNodeEditable(m_hoveredNodeItem->id())) {
                        if (m_document->isNodeConnectable(m_hoveredNodeItem->id())) {
                            emit addEdge(m_addFromNodeItem->id(), m_hoveredNodeItem->id());
                            emit groupOperationAdded();
                            emit setEditMode(Document::EditMode::Select);
                            return true;
                        }
                    }
                }

                // 2) مكان الماوس في المسقط النشط
                QPointF cursorPos = m_cursorNodeItem->origin();
                QPointF mainProfile = cursorPos;
                QPointF sideProfile = cursorPos;

                // 3) الفكرة الجديدة: لو فيه كرة أم مختارة
                // الكرة الجديدة تبدأ من نفس مركز الأم، والمسقط الآخر يورث العمق كاملا
                if (m_addFromNodeItem) {
                    auto itemIt = nodeItemMap.find(m_addFromNodeItem->id());
                    if (itemIt != nodeItemMap.end() && itemIt->second.first && itemIt->second.second) {
                        QPointF parentMain = itemIt->second.first->origin();
                        QPointF parentSide = itemIt->second.second->origin();
                        // نحن نرسم في المسقط الذي اخترته عند الدخول لوضع Add
                        // المسقط النشط يأخذ X و Y من الماوس، والمسقط الآخر يأخذ عمقه من الأم
                        if (m_document->nodeAddProfile == Document::Profile::Side) {
                            // أنت ترسم في Side: X في Main يأتي من الأم، و Y يأتي من الماوس
                            mainProfile.setX(parentMain.x());
                            mainProfile.setY(cursorPos.y());
                            sideProfile = cursorPos;
                            // Y في Side يجب أن يساوي Y في Main حتى لا تقفز الكرة عموديا
                            sideProfile.setY(cursorPos.y());
                        } else {
                            // أنت ترسم في Main (الحالة العادية): Z في Side يأتي من الأم
                            mainProfile = cursorPos;
                            sideProfile.setX(parentSide.x());
                            sideProfile.setY(cursorPos.y());
                        }
                        // ملاحظة مهمة: بهذا الشكل، لو ضغطت فوق مركز الأم تماما،
                        // الكرة الجديدة ستولد فوقها تماما بنفس المركز، وهذا هو طلبك: "ابدأ من نفس المركز"
                    }
                } else {
                    // 4) لو مفيش كرة أم: لا ترم الكرة بعيدا بربع الشاشة كما كان يفعل الكود القديم
                    // ضعها في مكان الماوس بالضبط، وورّث آخر عمق استخدمته، أو 0 لأول كرة
                    // هذا يلغي القفزة المزعجة التي كانت تجبرك على الذهاب لـ Side لتصحيحها
                    mainProfile = cursorPos;
                    sideProfile = cursorPos;
                    // إذا سبق وأضفت كرات، حافظ على نفس العمق الأخير
                    // m_lastAddedZ هو بالوحدات الموحدة، نحوله لمكان على الشاشة
                    if (m_lastAddedX != 0 || m_lastAddedY != 0 || m_lastAddedZ != 0) {
                        QPointF lastDepthScene = scenePosFromUnified(QPointF(m_lastAddedZ, 0));
                        sideProfile.setX(lastDepthScene.x());
                    }
                    // إذا كانت هذه أول كرة إطلاقا، سيبقى sideProfile = cursorPos، أي Z = X من الماوس، وهذا طبيعي
                }

                QPointF unifiedMainPos = scenePosToUnified(mainProfile);
                QPointF unifiedSidePos = scenePosToUnified(sideProfile);
                if (isFloatEqual(m_lastAddedX, unifiedMainPos.x()) && isFloatEqual(m_lastAddedY, unifiedMainPos.y()) && isFloatEqual(m_lastAddedZ, unifiedSidePos.x()))
                    return true;
                m_lastAddedX = unifiedMainPos.x();
                m_lastAddedY = unifiedMainPos.y();
                m_lastAddedZ = unifiedSidePos.x();
                if (m_rotated)
                    emit addNode(unifiedMainPos.y(), unifiedMainPos.x(), unifiedSidePos.x(), sceneRadiusToUnified(m_cursorNodeItem->radius()), nullptr == m_addFromNodeItem ? dust3d::Uuid() : m_addFromNodeItem->id());
                else
                    emit addNode(unifiedMainPos.x(), unifiedMainPos.y(), unifiedSidePos.x(), sceneRadiusToUnified(m_cursorNodeItem->radius()), nullptr == m_addFromNodeItem ? dust3d::Uuid() : m_addFromNodeItem->id());
                emit groupOperationAdded();
                return true;
            }
        } else if (Document::EditMode::Select == m_document->editMode) {
            bool processed = false;
            if (m_hoveredOriginItem != m_checkedOriginItem) {
                if (m_checkedOriginItem) {
                    m_checkedOriginItem->setChecked(false);
                    m_checkedOriginItem->setHovered(false);
                }
                m_checkedOriginItem = m_hoveredOriginItem;
                if (m_checkedOriginItem) {
                    m_checkedOriginItem->setChecked(true);
                }
            }
            if (m_checkedOriginItem) {
                if (!m_moveStarted) {
                    m_moveStarted = true;
                    m_lastScenePos = mouseEventScenePos(event);
                    m_moveHappened = false;
                    processed = true;
                }
            } else {
                if ((nullptr == m_hoveredNodeItem || m_rangeSelectionSet.find(m_hoveredNodeItem) == m_rangeSelectionSet.end()) && (nullptr == m_hoveredEdgeItem || m_rangeSelectionSet.find(m_hoveredEdgeItem) == m_rangeSelectionSet.end())) {
                    if (!QGuiApplication::queryKeyboardModifiers().testFlag(Qt::ControlModifier)) {
                        clearRangeSelection();
                    }
                    if (!QGuiApplication::queryKeyboardModifiers().testFlag(Qt::AltModifier)) {
                        if (m_hoveredNodeItem) {
                            addItemToRangeSelection(m_hoveredNodeItem);
                        } else if (m_hoveredEdgeItem) {
                            addItemToRangeSelection(m_hoveredEdgeItem);
                        }
                    }
                }
                if (QGuiApplication::queryKeyboardModifiers().testFlag(Qt::AltModifier)) {
                    if (m_hoveredNodeItem) {
                        removeItemFromRangeSelection(m_hoveredNodeItem);
                    } else if (m_hoveredEdgeItem) {
                        removeItemFromRangeSelection(m_hoveredEdgeItem);
                    }
                }
                if (!m_rangeSelectionSet.empty()) {
                    if (!QGuiApplication::queryKeyboardModifiers().testFlag(Qt::ControlModifier)) {
                        if (!m_moveStarted) {
                            m_moveStarted = true;
                            m_lastScenePos = mouseEventScenePos(event);
                            m_moveHappened = false;
                            processed = true;
                        }
                    }
                }
            }
            if (processed) {
                return true;
            }
        } else if (Document::EditMode::Pick == m_document->editMode) {
            if (m_hoveredNodeItem) {
                emit nodePicked(m_hoveredNodeItem->id());
            }
        }
    }

    if (event->button() == Qt::LeftButton) {
        if (Document::EditMode::Select == m_document->editMode) {
            if (!m_rangeSelectionStarted) {
                m_rangeSelectionStartPos = mouseEventScenePos(event);
                m_selectionItem->reset(m_rangeSelectionStartPos);
                m_rangeSelectionStarted = true;
            }
        }
    }
    return false;
}
