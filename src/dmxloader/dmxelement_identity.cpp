// Element identity and empty-element construction. Attribute ownership and
// graph cleanup are implemented separately; the context owns element storage.
#include "dmxloader/dmxelement.h"
#include <new>
CUtlSymbolTableLargeMT CDmxElement::s_TypeSymbols;
CDmxElement::CDmxElement(const char *type)
    : m_Type(s_TypeSymbols.AddString(type)), m_nLockCount(0),
      m_bResortNeeded(false), m_bIsMarkedForDeletion(false) {
    CreateUniqueId(&m_Id);
}
CDmxElement *CreateDmxElement(const char *type) {
    void *storage = DMXAlloc(sizeof(CDmxElement));
    return storage ? ::new (storage) CDmxElement(type) : nullptr;
}
CUtlSymbolLarge CDmxElement::GetType() const { return m_Type; }
const char *CDmxElement::GetTypeString() const { return m_Type.String(); }
const DmObjectId_t &CDmxElement::GetId() const { return m_Id; }
int CDmxElement::AttributeCount() const { return m_Attributes.Count(); }
