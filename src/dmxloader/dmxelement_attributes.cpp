#include "dmxloader/dmxelement.h"
#include <new>

void CDmxElement::Resort() const {
    if (!m_bResortNeeded) return;
    AttributeList_t &attributes = const_cast<AttributeList_t&>(m_Attributes);
    // Renaming changes keys without setting CUtlSortVector's insertion flag.
    attributes.RedoSort(true);
    m_bResortNeeded = false;
    for (int i = attributes.Count()-1; i >= 1; --i) {
        if (attributes[i] && attributes[i-1] &&
            attributes[i]->GetNameSymbol() == attributes[i-1]->GetNameSymbol()) {
            Warning("Duplicate attribute name %s encountered\n", attributes[i]->GetName());
            attributes.Remove(i);
        }
    }
}
void CDmxElement::LockForChanges(bool lock) {
    if (lock) ++m_nLockCount;
    else if (--m_nLockCount == 0) Resort();
}
int CDmxElement::FindAttribute(const char *name) const {
    Resort();
    CDmxAttribute key(name);
    CDmxAttribute *pointer = &key;
    return m_Attributes.Find(pointer);
}
int CDmxElement::FindAttribute(CUtlSymbolLarge name) const {
    Resort();
    CDmxAttribute key(name);
    CDmxAttribute *pointer = &key;
    return m_Attributes.Find(pointer);
}
CDmxAttribute *CDmxElement::AddAttribute(const char *name) {
    int index = FindAttribute(name);
    if (index >= 0) return m_Attributes[index];
    LockForChanges(true);
    m_bResortNeeded = true;
    void *storage = DMXAlloc(sizeof(CDmxAttribute));
    CDmxAttribute *attribute = storage ? ::new(storage) CDmxAttribute(name) : nullptr;
    m_Attributes.InsertNoSort(attribute);
    LockForChanges(false);
    return attribute;
}
bool CDmxElement::HasAttribute(const char *name) const { return FindAttribute(name) >= 0; }
CDmxAttribute *CDmxElement::GetAttribute(const char *name) {
    int index = FindAttribute(name);
    return index >= 0 ? m_Attributes[index] : nullptr;
}
const CDmxAttribute *CDmxElement::GetAttribute(const char *name) const {
    int index = FindAttribute(name);
    return index >= 0 ? m_Attributes[index] : nullptr;
}
CDmxAttribute *CDmxElement::GetAttribute(int index) { return m_Attributes[index]; }
const CDmxAttribute *CDmxElement::GetAttribute(int index) const { return m_Attributes[index]; }
void CDmxElement::RemoveAllAttributes() {
    for (int i = 0; i < m_Attributes.Count(); ++i)
        if (m_Attributes[i]) m_Attributes[i]->~CDmxAttribute();
    m_bResortNeeded = false;
    m_Attributes.RemoveAll();
}
CDmxElement::~CDmxElement() {
    LockForChanges(true);
    RemoveAllAttributes();
    LockForChanges(false);
}
void CDmxElement::AddElementsToDelete(CUtlVector<CDmxElement*> &elements) {
    if (m_bIsMarkedForDeletion) return;
    m_bIsMarkedForDeletion = true;
    elements.AddToTail(this);
    for (int i = 0; i < m_Attributes.Count(); ++i) {
        CDmxAttribute *attribute = m_Attributes[i];
        if (attribute->GetType() == AT_ELEMENT) {
            CDmxElement *child = attribute->GetValue<CDmxElement*>();
            if (child) child->AddElementsToDelete(elements);
        } else if (attribute->GetType() == AT_ELEMENT_ARRAY) {
            const CUtlVector<CDmxElement*> &children = attribute->GetArray<CDmxElement*>();
            for (int j = 0; j < children.Count(); ++j)
                if (children[j]) children[j]->AddElementsToDelete(elements);
        }
    }
}
void CDmxElement::RemoveAllElementsRecursive() {
    CUtlVector<CDmxElement*> elements;
    AddElementsToDelete(elements);
    // Collect before destroying: graphs may contain cycles and shared children.
    for (int i = 0; i < elements.Count(); ++i) elements[i]->~CDmxElement();
}
void CleanupDMX(CDmxElement *element) {
    if (element) element->RemoveAllElementsRecursive();
}

void CDmxElement::RemoveAttribute(const char *name) {
    LockForChanges(true);
    int index = FindAttribute(name);
    if (index >= 0) {
        if (m_Attributes[index]) m_Attributes[index]->~CDmxAttribute();
        m_Attributes.Remove(index);
    }
    LockForChanges(false);
}
void CDmxElement::RemoveAttributeByPtr(CDmxAttribute *attribute) {
    LockForChanges(true);
    for (int i = 0; i < m_Attributes.Count(); ++i) {
        if (m_Attributes[i] != attribute) continue;
        if (attribute) attribute->~CDmxAttribute();
        m_Attributes.Remove(i);
        break;
    }
    LockForChanges(false);
}
void CDmxElement::RenameAttribute(const char *name, const char *newName) {
    LockForChanges(true);
    if (V_stricmp(name, newName) != 0) {
        int index = FindAttribute(name);
        if (index >= 0) {
            if (HasAttribute(newName)) {
                Warning("Cannot rename attribute %s to existing name %s\n", name, newName);
            } else {
                // HasAttribute interns newName before the lookup-only SetName.
                m_Attributes[index]->SetName(newName);
                m_bResortNeeded = true;
            }
        }
    }
    LockForChanges(false);
}
const char *CDmxElement::GetName() const { return GetValueString("name"); }
void CDmxElement::SetName(const char *name) { SetValue("name", CUtlString(name)); }
void CDmxElement::SetId(const DmObjectId_t &id) { CopyUniqueId(id, &m_Id); }
