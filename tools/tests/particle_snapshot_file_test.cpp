#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>
#include "filesystem.h"
#include "tier1/utlbuffer.h"
#include "tier1/utlbufferutil.h"
#include "particles/particles.h"
#include "dmxloader/dmxloader.h"
#include "dmx_test_filesystem.h"

IFileSystem *g_pFullFileSystem = nullptr;
extern DmxElementUnpackStructure_t *s_pParticleSnapshotUnpack;
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "snapshot file line %d: %s\n", __LINE__, #x); return 1; } } while (0)

int main()
{
    // Native Windows x86 PDB member offsets, checked independently of the
    // descriptor's offsetof expressions. This test does not assert other ABIs.
    CHECK(s_pParticleSnapshotUnpack);
    const char *names[] = {"particle_attribute_to_container_attribute", "container_attribute_to_particle_attribute"};
    const int offsets[] = {808, 904}, counts[] = {24, 32};
    for (int i = 0; i < 2; ++i)
    {
        const auto &field = s_pParticleSnapshotUnpack[i];
        CHECK(!strcmp(field.m_pAttributeName, names[i]));
        CHECK(!strcmp(field.m_pDefaultString, "-1"));
        CHECK(field.m_AttributeType == AT_INT_ARRAY && field.m_nSize == 4);
        CHECK(field.m_nOffset == offsets[i] && field.m_nArrayLength == counts[i]);
    }
    CHECK(!s_pParticleSnapshotUnpack[2].m_pAttributeName);
    // Version-1 SOA files represent integer storage as float bits. Exercise
    // finite bit patterns across all exponents, including signed subnormals.
    unsigned state = 0x17324abc;
    for (unsigned i = 0; i < 65536; ++i)
    {
        state = state * 1664525u + 1013904223u;
        unsigned bits = i < 256 ? i : state;
        if ((bits & 0x7f800000u) == 0x7f800000u) continue;
        float value, decoded = 0;
        memcpy(&value, &bits, sizeof(value));
        CUtlBuffer text(0, 0, CUtlBuffer::TEXT_BUFFER);
        CHECK(Serialize(text, value));
        CUtlBuffer input(text.Base(), text.TellPut(), CUtlBuffer::TEXT_BUFFER | CUtlBuffer::READ_ONLY);
        CHECK(Unserialize(input, decoded));
        CHECK(!memcmp(&value, &decoded, sizeof(value)));
    }
    _mkdir("particle-snapshot-files");
    DmxFileSystem filesystem;
    filesystem.expectedID = "GAME";
    g_pFullFileSystem = &filesystem;
    for (int text = 0; text < 2; ++text)
        for (int borrowed = 0; borrowed < 2; ++borrowed)
        {
            CParticleSnapshot original, loaded;
            CSOAContainer external;
            if (borrowed)
            {
                external.SetAttributeType(3, ATTRDATATYPE_FLOAT, true);
                external.SetAttributeType(31, ATTRDATATYPE_INT, true);
                external.AllocateData(5, 2, 2);
                CHECK(original.InitExternal(&external, 3, PARTICLE_ATTRIBUTE_RADIUS, 31, PARTICLE_ATTRIBUTE_PARTICLE_ID, -1));
            }
            else CHECK(original.Init(5, 2, 2, 3, PARTICLE_ATTRIBUTE_RADIUS, 31, PARTICLE_ATTRIBUTE_PARTICLE_ID, -1));
            for (int z = 0; z < 2; ++z) for (int y = 0; y < 2; ++y) for (int x = 0; x < 5; ++x)
            {
                *original.ElementPointer<float>(PARTICLE_ATTRIBUTE_RADIUS, x,y,z) = float(x+10*y+100*z)*0.125f;
                *original.ElementPointer<int>(PARTICLE_ATTRIBUTE_PARTICLE_ID, x,y,z) = x+10*y+100*z;
            }
            char file[128]; sprintf(file, "particle-snapshot-files/snapshot-%d-%d.psf", text, borrowed);
            CHECK(original.Serialize(file, text != 0));
            CHECK(loaded.Unserialize(file));
            CHECK(loaded.NumCols() == 5 && loaded.NumRows() == 2 && loaded.NumSlices() == 2);
            CHECK(loaded.GetContainer() != original.GetContainer());
            for (int z = 0; z < 2; ++z) for (int y = 0; y < 2; ++y) for (int x = 0; x < 5; ++x)
            {
                CHECK(*loaded.ElementPointer<float>(PARTICLE_ATTRIBUTE_RADIUS,x,y,z) == float(x+10*y+100*z)*0.125f);
                CHECK(*loaded.ElementPointer<int>(PARTICLE_ATTRIBUTE_PARTICLE_ID,x,y,z) == x+10*y+100*z);
            }
            CHECK(!loaded.Unserialize("particle-snapshot-files/missing.psf") && loaded.IsValid());
            CHECK(!original.Serialize("particle-snapshot-files/wrong.dmx", true));
            // Inspect the graph independently, then corrupt its serialized map.
            BeginDMXContext();
            CDmxElement *root = nullptr;
            CHECK(UnserializeDMX(file, "GAME", text != 0, &root));
            CHECK(!strcmp(root->GetTypeString(), "CDmeElement"));
            CDmxElement *snapshot = root->GetValue<CDmxElement *>("particle_snapshot");
            CHECK(snapshot && !strcmp(snapshot->GetTypeString(), "CDmeParticleSnapshot"));
            CHECK(snapshot->GetValue<int>("version") == 1);
            CHECK(snapshot->GetArray<int>("particle_attribute_to_container_attribute").Count() == 24);
            CHECK(snapshot->GetArray<int>("container_attribute_to_particle_attribute").Count() == 32);
            CHECK(!strcmp(snapshot->GetValue<CDmxElement *>("container")->GetTypeString(), "CDmeSOAContainer"));
            CParticleSnapshot metadata;
            snapshot->UnpackIntoStructure(&metadata, s_pParticleSnapshotUnpack);
            CDmxElement *packed = CreateDmxElement("CDmeParticleSnapshot");
            packed->AddAttributesFromStructure(&metadata, s_pParticleSnapshotUnpack);
            for (int mapping = 0; mapping < 2; ++mapping)
            {
                const auto &expected = snapshot->GetArray<int>(names[mapping]);
                const auto &actual = packed->GetArray<int>(names[mapping]);
                CHECK(actual.Count() == counts[mapping]);
                CHECK(!memcmp(actual.Base(), expected.Base(), counts[mapping] * sizeof(int)));
            }
            CleanupDMX(packed);
            snapshot->GetAttribute("particle_attribute_to_container_attribute")->GetArrayForEdit<int>()[PARTICLE_ATTRIBUTE_RADIUS] = 32;
            CHECK(SerializeDMX("particle-snapshot-files/invalid.psf", "GAME", text != 0, root));
            CleanupDMX(root); EndDMXContext(true);
            CHECK(!loaded.Unserialize("particle-snapshot-files/invalid.psf") && !loaded.IsValid());
            original.Purge();
            if (borrowed) CHECK(external.NumCols() == 5 && *external.ElementPointer<int>(31,4,1,1) == 114);
        }
    CHECK(filesystem.opens == filesystem.closes);
    g_pFullFileSystem = nullptr;
    puts("PASS: four text/binary owned/borrowed snapshot roundtrips and invalid mapping rejection");
    return 0;
}
