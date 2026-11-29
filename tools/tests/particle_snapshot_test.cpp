#include "particles/particles.h"
#include <cstdio>

#define CHECK(condition) do { if (!(condition)) { fprintf(stderr, "line %d: %s\n", __LINE__, #condition); return 1; } } while (0)

int main()
{
    static_assert(sizeof(CParticleSnapshot) == 1032, "Native snapshot layout");
    CParticleSnapshot snapshot;
    CHECK(!snapshot.IsValid());
    // Independently decoded from the development InitAttributeTable routine.
    const int nativeTypes[24] = {1,0,1,0,0,0,1,0,0,0,0,2,0,0,2,1,0,1,1,0,1,1,1,0};
    for (int attribute = 0; attribute < 24; ++attribute)
    {
        CHECK(snapshot.Init(4, 1, 1, 31, attribute, -1));
        CHECK(snapshot.HasAttribute(attribute, static_cast<EAttributeDataType>(nativeTypes[attribute])));
        CHECK(snapshot.GetContainer()->GetAttributeType(31) == nativeTypes[attribute]);
    }
    snapshot.Purge();
    CParticleSnapshot::AttributeMapVector maps;
    maps.AddToTail(CParticleSnapshot::AttributeMap(31, PARTICLE_ATTRIBUTE_PARTICLE_ID));
    maps.AddToTail(CParticleSnapshot::AttributeMap(0, PARTICLE_ATTRIBUTE_RADIUS));
    maps.AddToTail(CParticleSnapshot::AttributeMap(7, PARTICLE_ATTRIBUTE_XYZ));
    for (int width = 1; width <= 9; ++width)
    {
        CHECK(snapshot.Init(width, 2, 3, maps));
        CHECK(snapshot.NumCols() == width && snapshot.NumRows() == 2 && snapshot.NumSlices() == 3);
        CHECK(snapshot.HasAttribute(PARTICLE_ATTRIBUTE_PARTICLE_ID, ATTRDATATYPE_INT));
        CHECK(snapshot.HasAttribute(PARTICLE_ATTRIBUTE_RADIUS, ATTRDATATYPE_FLOAT));
        CHECK(snapshot.HasAttribute(PARTICLE_ATTRIBUTE_XYZ, ATTRDATATYPE_4V));
        CHECK(!snapshot.HasAttribute(PARTICLE_ATTRIBUTE_ALPHA, ATTRDATATYPE_FLOAT));
        *snapshot.ElementPointer<int>(PARTICLE_ATTRIBUTE_PARTICLE_ID, width-1, 1, 2) = width * 17;
        *snapshot.ElementPointer<float>(PARTICLE_ATTRIBUTE_RADIUS, width-1, 1, 2) = width * 0.5f;
        CHECK(*snapshot.GetContainer()->ElementPointer<int>(31, width-1, 1, 2) == width * 17);
        CHECK(*snapshot.GetContainer()->ElementPointer<float>(0, width-1, 1, 2) == width * 0.5f);
        CHECK(!snapshot.Init(0, 2, 3, maps) && snapshot.IsValid());
    }
    // A repeated identical mapping is idempotent; conflicting mappings purge.
    maps.AddToTail(CParticleSnapshot::AttributeMap(31, PARTICLE_ATTRIBUTE_PARTICLE_ID));
    CHECK(snapshot.Init(2, 1, 1, maps));
    maps.AddToTail(CParticleSnapshot::AttributeMap(30, PARTICLE_ATTRIBUTE_PARTICLE_ID));
    CHECK(!snapshot.Init(2, 1, 1, maps) && !snapshot.IsValid());
    maps.RemoveAll();
    CHECK(snapshot.Init(2, 1, 1, 3, PARTICLE_ATTRIBUTE_ALPHA, -1));
    CHECK(!snapshot.Init(1, 1, 1, maps) && snapshot.IsValid());
    CHECK(!snapshot.Init(1, 1, 1, 32, PARTICLE_ATTRIBUTE_ALPHA, -1) && !snapshot.IsValid());
    CHECK(!snapshot.Init(1, 1, 1, 0, MAX_PARTICLE_ATTRIBUTES, -1) && !snapshot.IsValid());

    CSOAContainer external;
    external.SetAttributeType(9, ATTRDATATYPE_FLOAT, true);
    external.AllocateData(5, 1, 1);
    external.FillAttr(9, 0.75f);
    CHECK(snapshot.InitExternal(&external, 9, PARTICLE_ATTRIBUTE_ALPHA, -1));
    CHECK(snapshot.GetContainer() == &external);
    *snapshot.ElementPointer<float>(PARTICLE_ATTRIBUTE_ALPHA, 4) = 0.25f;
    snapshot.Purge();
    CHECK(external.NumCols() == 5 && *external.ElementPointer<float>(9, 4) == 0.25f);
    CHECK(!snapshot.InitExternal(&external, 9, PARTICLE_ATTRIBUTE_PARTICLE_ID, -1));
    CHECK(!snapshot.IsValid() && external.HasAllocatedMemory(9));
    CHECK(!snapshot.InitExternal(&external, 8, PARTICLE_ATTRIBUTE_ALPHA, -1));
    CHECK(!snapshot.InitExternal(nullptr, 9, PARTICLE_ATTRIBUTE_ALPHA, -1));
    CSOAContainer constant;
    constant.SetAttributeType(9, ATTRDATATYPE_FLOAT, false);
    constant.AllocateData(1, 1, 1);
    CHECK(!snapshot.InitExternal(&constant, 9, PARTICLE_ATTRIBUTE_ALPHA, -1));
    CHECK(snapshot.Init(1, 1, 1, 0, PARTICLE_ATTRIBUTE_ALPHA, -1));
    CHECK(!snapshot.InitExternal(const_cast<CSOAContainer *>(snapshot.GetContainer()), 0, PARTICLE_ATTRIBUTE_ALPHA, -1));
    CHECK(snapshot.IsValid());
    snapshot.Purge(); snapshot.Purge();
    CHECK(!snapshot.IsValid());
    puts("PASS: native snapshot storage, mapping, borrowed ownership and failure states");
    return 0;
}
