#include "dmxloader/dmxelement.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"failed line %d\n",__LINE__);exit(10);} } while(0)
template<class T> void ArrayCase(CDmxAttribute *attribute, FILE *out) {
    auto &values=attribute->GetArrayForEdit<T>();
    CHECK(values.Count()==0);
    values.SetCount(3);
    CHECK(attribute->GetArrayCount()==3);
    CHECK(&attribute->GetArrayForEdit<T>()==&values);
    CHECK(&attribute->GetArray<T>()==&values);
    int record[4]={attribute->GetType(),attribute->GetArrayCount(),0,0};
    values.RemoveAll();record[2]=attribute->GetArrayCount();
    attribute->SetValue(1234);record[3]=attribute->GetArrayCount();
    CHECK(attribute->GetValue<int>()==1234);
    CHECK(fwrite(record,sizeof(record),1,out)==1);
}
int main(int argc,char **argv) {
    if(argc!=2)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    for(int cycle=0;cycle<8;++cycle) {
        BeginDMXContext();
        CDmxElement *root=CreateDmxElement("root");CHECK(root);
        CDmxAttribute *a=root->AddAttribute("Value");CHECK(a);
        CHECK(a->GetType()==AT_UNKNOWN && a->GetArrayCount()==0);
        CHECK(strcmp(a->GetName(),"Value")==0);
        CHECK(root->AddAttribute("Value")==a);
        CHECK(root->HasAttribute("Value") && !root->HasAttribute("value") && root->GetAttribute("absent")==nullptr);
        CHECK(root->GetAttribute(0)==a);
        a->SetName("never_interned");CHECK(strcmp(a->GetName(),"")==0);
        CHECK(!root->HasAttribute("renamed")); // Lookup interns the name.
        a->SetName("renamed");CHECK(strcmp(a->GetName(),"renamed")==0);
        char text[]="owned string";a->SetValue(text);text[0]='X';
        CHECK(strcmp(a->GetValueString(),"owned string")==0);
        a->SetValue(static_cast<const char*>(nullptr));CHECK(strcmp(a->GetValueString(),"")==0);
        unsigned char bytes[]={0,1,0,255,91};a->SetValue(bytes,sizeof(bytes));bytes[1]=2;
        const CUtlBinaryBlock &block=a->GetValue<CUtlBinaryBlock>();
        CHECK(block.Length()==5 && static_cast<const unsigned char*>(block.Get())[1]==1);
        auto &strings=a->GetArrayForEdit<CUtlString>();
        strings.AddToTail(CUtlString("first"));strings.AddToTail(CUtlString("second"));
        CHECK(strcmp(strings[1].String(),"second")==0);
        a->SetValue(17);CHECK(a->GetValue<int>()==17 && a->GetArrayCount()==0);
        ArrayCase<CDmxElement*>(a,out);
        ArrayCase<int>(a,out);
        ArrayCase<float>(a,out);
        ArrayCase<bool>(a,out);
        ArrayCase<CUtlString>(a,out);
        ArrayCase<CUtlBinaryBlock>(a,out);
        ArrayCase<DmeTime_t>(a,out);
        ArrayCase<Color>(a,out);
        ArrayCase<Vector2D>(a,out);
        ArrayCase<Vector>(a,out);
        ArrayCase<Vector4D>(a,out);
        ArrayCase<QAngle>(a,out);
        ArrayCase<Quaternion>(a,out);
        ArrayCase<VMatrix>(a,out);
        root->RemoveAllAttributes();CHECK(root->AttributeCount()==0);
        CDmxElement *child=CreateDmxElement("child");
        root->AddAttribute("child")->SetValue(child);
        child->AddAttribute("parent")->SetValue(root);
        auto &children=root->AddAttribute("shared")->GetArrayForEdit<CDmxElement*>();
        children.AddToTail(child);children.AddToTail(child);children.AddToTail(nullptr);
        child->AddAttribute("payload")->SetValue("released during graph cleanup");
        CleanupDMX(root);CleanupDMX(nullptr);
        EndDMXContext(cycle%2!=0);
    }
    CHECK(fclose(out)==0);
    puts("DMX storage: 112 typed array replacements, scalar ownership, lookup and cyclic/shared graph cleanup passed.");
}
