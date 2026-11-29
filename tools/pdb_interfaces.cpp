// Read-only DIA extraction of interface method slots and type signatures.
#include <windows.h>
#include <dia2.h>
#include <cstdio>
#include <string>
#include <vector>
#include <algorithm>
#include <iostream>
#include <sstream>
#include <iomanip>

static std::string utf8(const wchar_t* s) {
    if (!s) return "";
    int n=WideCharToMultiByte(CP_UTF8,0,s,-1,nullptr,0,nullptr,nullptr);
    std::string out(n,0); WideCharToMultiByte(CP_UTF8,0,s,-1,&out[0],n,nullptr,nullptr);
    out.pop_back(); return out;
}
static std::string name(IDiaSymbol* s) { BSTR b=nullptr; s->get_name(&b); auto r=utf8(b); SysFreeString(b); return r; }
static std::string quote(const std::string& s) {
    std::ostringstream o; o<<'"'; for(unsigned char c:s) {
        if(c=='"'||c=='\\') o<<'\\'<<c;
        else if(c<32) o<<"\\u"<<std::hex<<std::setw(4)<<std::setfill('0')<<(int)c<<std::dec;
        else o<<c;
    } o<<'"';return o.str();
}
static std::string type(IDiaSymbol* s, int depth=0) {
    if(!s||depth>16)return "<?>";
    DWORD tag=0, base=0; ULONGLONG len=0; BOOL ref=FALSE,cn=FALSE;
    s->get_symTag(&tag);s->get_length(&len);s->get_constType(&cn);
    IDiaSymbol* t=nullptr; std::string out;
    if(tag==SymTagPointerType) {
        s->get_type(&t);s->get_reference(&ref);out=type(t,depth+1)+(ref?" &":" *");
    } else if(tag==SymTagFunctionType) {
        s->get_type(&t);out=type(t,depth+1)+" (";
        IDiaEnumSymbols* e=nullptr;s->findChildren(SymTagFunctionArgType,nullptr,nsNone,&e);
        if(e){IDiaSymbol* a=nullptr;ULONG got=0;bool first=true;
            while(e->Next(1,&a,&got)==S_OK&&got){IDiaSymbol* at=nullptr;a->get_type(&at);if(!first)out+=", ";out+=type(at,depth+1);first=false;if(at)at->Release();a->Release();}e->Release();}
        out+=")";
    } else if(tag==SymTagBaseType) {
        s->get_baseType(&base);
        switch(base){case 1:out="void";break;case 2:out="char";break;case 3:out="wchar_t";break;
        case 6:out=len==1?"signed char":len==2?"short":len==8?"__int64":"int";break;
        case 7:out=len==1?"unsigned char":len==2?"unsigned short":len==8?"unsigned __int64":"unsigned int";break;
        case 8:out=len==8?"double":"float";break;case 10:out="bool";break;case 13:out="long";break;case 14:out="unsigned long";break;default:out="base_"+std::to_string(base);}
    } else if(tag==SymTagArrayType){s->get_type(&t);out=type(t,depth+1)+"[]";}
    else out=name(s);
    if(t)t->Release();return cn?"const "+out:out;
}
// C++ declarator for a type; '@' marks where a parameter name belongs.
static std::string decl(IDiaSymbol* s, const std::string& inner, int depth=0) {
    if(!s||depth>16)return "<?> "+inner;
    DWORD tag=0, base=0; ULONGLONG len=0; BOOL ref=FALSE,cn=FALSE,vol=FALSE;
    s->get_symTag(&tag);s->get_length(&len);s->get_constType(&cn);s->get_volatileType(&vol);
    IDiaSymbol* t=nullptr; std::string out;
    if(tag==SymTagPointerType) {
        s->get_type(&t);s->get_reference(&ref);
        DWORD ptag=0; if(t)t->get_symTag(&ptag);
        std::string d=std::string(ref?"&":"*")+(cn?" const ":"")+inner;
        if(ptag==SymTagFunctionType||ptag==SymTagArrayType)d="("+d+")";
        out=decl(t,d,depth+1);
    } else if(tag==SymTagFunctionType) {
        s->get_type(&t);std::string args;
        IDiaEnumSymbols* e=nullptr;s->findChildren(SymTagFunctionArgType,nullptr,nsNone,&e);
        if(e){IDiaSymbol* a=nullptr;ULONG got=0;bool first=true;
            while(e->Next(1,&a,&got)==S_OK&&got){IDiaSymbol* at=nullptr;a->get_type(&at);
                DWORD atag=0,ab=1;if(at){at->get_symTag(&atag);if(atag==SymTagBaseType)at->get_baseType(&ab);}
                if(!first)args+=", ";first=false;
                args+=(atag==SymTagBaseType&&ab==0)?std::string("..."):decl(at,"",depth+1);
                if(at)at->Release();a->Release();}e->Release();}
        out=decl(t,inner+"("+args+")",depth+1);
    } else if(tag==SymTagArrayType) {
        s->get_type(&t);ULONGLONG el=0;if(t)t->get_length(&el);
        out=decl(t,inner+"["+(el?std::to_string(len/el):std::string())+"]",depth+1);
    } else {
        std::string b=tag==SymTagBaseType?type(s,depth+1):name(s);
        if(tag==SymTagBaseType&&cn&&b.rfind("const ",0)==0)b=b.substr(6);
        if(tag==SymTagUDT||tag==SymTagEnum)b="::"+b;
        out=std::string(cn?"const ":"")+(vol?"volatile ":"")+b+(inner.empty()?"":" "+inner);
    }
    if(t)t->Release();return out;
}
static void check(HRESULT hr,const char* op){if(FAILED(hr)){std::cerr<<op<<" failed: 0x"<<std::hex<<hr<<"\n";exit(2);}}
int wmain(int argc,wchar_t** argv){
    if(argc<4){std::cerr<<"usage: pdb_interfaces DIA_DLL PDB TYPE [TYPE...]\n";return 2;}
    check(CoInitializeEx(nullptr,COINIT_MULTITHREADED),"COM");
    HMODULE dll=LoadLibraryW(argv[1]);if(!dll){std::cerr<<"Load DIA failed\n";return 2;}
    auto get=(HRESULT(WINAPI*)(REFCLSID,REFIID,void**))GetProcAddress(dll,"DllGetClassObject");
    IClassFactory* f=nullptr;check(get(__uuidof(DiaSource),IID_IClassFactory,(void**)&f),"DIA factory");
    IDiaDataSource* ds=nullptr;check(f->CreateInstance(nullptr,__uuidof(IDiaDataSource),(void**)&ds),"DIA source");f->Release();
    check(ds->loadDataFromPdb(argv[2]),"load PDB");IDiaSession* session=nullptr;check(ds->openSession(&session),"open PDB");
    IDiaSymbol* global=nullptr;check(session->get_globalScope(&global),"global");
    GUID guid={};DWORD age=0;global->get_guid(&guid);global->get_age(&age);wchar_t gs[40];StringFromGUID2(guid,gs,40);
    // Function queries expose named parameters for native ABI migration.
    if(argc>3&&wcsncmp(argv[3],L"function:",9)==0){
        std::cout<<"{\"functions\":[";bool firstFunction=true;
        for(int i=3;i<argc;++i){IDiaEnumSymbols* fs=nullptr;
            check(global->findChildren(SymTagFunction,argv[i]+9,nsfCaseSensitive,&fs),"find function");
            if(!fs)continue;IDiaSymbol* fn=nullptr;ULONG got=0;
            while(fs->Next(1,&fn,&got)==S_OK&&got){
                DWORD rva=0;ULONGLONG length=0;fn->get_relativeVirtualAddress(&rva);fn->get_length(&length);
                if(!firstFunction)std::cout<<",";firstFunction=false;
                std::cout<<"{\"name\":"<<quote(name(fn))<<",\"rva\":"<<rva<<",\"length\":"<<length<<",\"parameters\":[";
                IDiaEnumSymbols* ps=nullptr;fn->findChildren(SymTagData,nullptr,nsNone,&ps);bool firstParameter=true;
                if(ps){IDiaSymbol* param=nullptr;while(ps->Next(1,&param,&got)==S_OK&&got){
                    DWORD kind=0;param->get_dataKind(&kind);
                    if(kind==DataIsParam){IDiaSymbol* pt=nullptr;param->get_type(&pt);LONG off=0;HRESULT hr=param->get_offset(&off);
                        if(!firstParameter)std::cout<<",";firstParameter=false;
                        std::cout<<"{\"name\":"<<quote(name(param))<<",\"type\":"<<quote(type(pt))<<",\"offset\":"<<(hr==S_OK?std::to_string(off):"null")<<"}";
                        if(pt)pt->Release();}param->Release();}ps->Release();}
                std::cout<<"]}";fn->Release();}fs->Release();}
        std::cout<<"]}\n";global->Release();session->Release();ds->Release();FreeLibrary(dll);CoUninitialize();return 0;
    }
    // Enumerators in anonymous enums cannot be queried by a stable type name.
    if(argc>3&&wcsncmp(argv[3],L"enumvalues:",11)==0){
        std::string prefix=utf8(argv[3]+11);
        IDiaEnumSymbols* enums=nullptr;check(global->findChildren(SymTagEnum,nullptr,nsNone,&enums),"find enums");
        std::cout<<"{\"values\":[";bool first=true;ULONG got=0;IDiaSymbol* en=nullptr;
        if(enums){while(enums->Next(1,&en,&got)==S_OK&&got){
            IDiaEnumSymbols* values=nullptr;en->findChildren(SymTagData,nullptr,nsNone,&values);
            if(values){IDiaSymbol* value=nullptr;while(values->Next(1,&value,&got)==S_OK&&got){
                std::string n=name(value);
                if(n.compare(0,prefix.size(),prefix)==0){VARIANT v;VariantInit(&v);
                    if(value->get_value(&v)==S_OK&&SUCCEEDED(VariantChangeType(&v,&v,0,VT_I8))){
                        if(!first)std::cout<<",";first=false;
                        std::cout<<"{\"enum\":"<<quote(name(en))<<",\"name\":"<<quote(n)<<",\"value\":"<<v.llVal<<"}";}
                    VariantClear(&v);}
                value->Release();}values->Release();}
            en->Release();}enums->Release();}
        std::cout<<"]}\n";global->Release();session->Release();ds->Release();FreeLibrary(dll);CoUninitialize();return 0;
    }
    // "enum:Name" arguments print enumerator values instead of UDT layouts.
    if(argc>3&&wcsncmp(argv[3],L"enum:",5)==0){
        std::cout<<"{\"enums\":{";bool firstEnum=true;
        for(int i=3;i<argc;++i){IDiaEnumSymbols* es=nullptr;
            if(FAILED(global->findChildren(SymTagEnum,argv[i]+5,nsfCaseSensitive,&es))||!es)continue;
            IDiaSymbol* en=nullptr;ULONG got=0;
            if(es->Next(1,&en,&got)==S_OK&&got){
                if(!firstEnum)std::cout<<",";firstEnum=false;
                std::cout<<quote(utf8(argv[i]+5))<<":{";
                IDiaEnumSymbols* vals=nullptr;en->findChildren(SymTagData,nullptr,nsNone,&vals);bool fv=true;
                if(vals){IDiaSymbol* v=nullptr;while(vals->Next(1,&v,&got)==S_OK&&got){VARIANT var;VariantInit(&var);
                    if(v->get_value(&var)==S_OK){VariantChangeType(&var,&var,0,VT_I4);
                        if(!fv)std::cout<<",";fv=false;std::cout<<quote(name(v))<<":"<<var.lVal;}
                    VariantClear(&var);v->Release();}vals->Release();}
                std::cout<<"}";en->Release();}
            es->Release();}
        std::cout<<"}}\n";return 0;}
    std::cout<<"{\"pdb\":"<<quote(utf8(argv[2]))<<",\"guid\":"<<quote(utf8(gs))<<",\"age\":"<<age<<",\"types\":[";
    bool firstType=true;
    for(int i=3;i<argc;++i){IDiaEnumSymbols* es=nullptr;check(global->findChildren(SymTagUDT,argv[i],nsfCaseSensitive,&es),"find type");
        IDiaSymbol* udt=nullptr;ULONG got=0;
        while(es->Next(1,&udt,&got)==S_OK&&got){
            if(!firstType)std::cout<<",";firstType=false;ULONGLONG len=0;udt->get_length(&len);
            std::cout<<"{\"name\":"<<quote(name(udt))<<",\"size\":"<<len<<",\"methods\":[";
            IDiaEnumSymbols* ms=nullptr;udt->findChildren(SymTagFunction,nullptr,nsNone,&ms);bool first=true;
            if(ms){IDiaSymbol* m=nullptr;while(ms->Next(1,&m,&got)==S_OK&&got){BOOL virt=FALSE,pure=FALSE,intro=FALSE;DWORD off=0,rva=0;
                m->get_virtual(&virt);m->get_pure(&pure);m->get_intro(&intro);HRESULT oh=m->get_virtualBaseOffset(&off);m->get_relativeVirtualAddress(&rva);
                if(virt){IDiaSymbol* mt=nullptr;m->get_type(&mt);if(!first)std::cout<<",";first=false;
                    BOOL cm=FALSE;IDiaSymbol* opt=nullptr;
                    if(mt&&mt->get_objectPointerType(&opt)==S_OK&&opt){IDiaSymbol* pt=nullptr;opt->get_type(&pt);if(pt){pt->get_constType(&cm);pt->Release();}opt->Release();}
                    std::string ret,params;bool va=false;
                    if(mt){IDiaSymbol* rt=nullptr;mt->get_type(&rt);ret=decl(rt,"");if(rt)rt->Release();
                        IDiaEnumSymbols* e=nullptr;mt->findChildren(SymTagFunctionArgType,nullptr,nsNone,&e);
                        if(e){IDiaSymbol* a=nullptr;ULONG ag=0;
                            while(e->Next(1,&a,&ag)==S_OK&&ag){IDiaSymbol* at=nullptr;a->get_type(&at);
                                DWORD atag=0,ab=1;if(at){at->get_symTag(&atag);if(atag==SymTagBaseType)at->get_baseType(&ab);}
                                if(atag==SymTagBaseType&&ab==0)va=true;
                                else{if(!params.empty())params+=",";params+=quote(decl(at,"@"));}
                                if(at)at->Release();a->Release();}e->Release();}}
                    std::cout<<"{\"name\":"<<quote(name(m))<<",\"ret\":"<<quote(ret)<<",\"params\":["<<params<<"],\"varargs\":"<<(va?"true":"false")
                             <<",\"type\":"<<quote(type(mt))<<",\"const\":"<<(cm?"true":"false")<<",\"offset\":"<<(oh==S_OK?std::to_string(off):"null")<<",\"intro\":"<<(intro?"true":"false")<<",\"pure\":"<<(pure?"true":"false")<<",\"rva\":"<<rva<<"}";
                    if(mt)mt->Release();}m->Release();}ms->Release();}
            std::cout<<"],\"fields\":[";
            IDiaEnumSymbols* fields=nullptr;udt->findChildren(SymTagData,nullptr,nsNone,&fields);bool firstField=true;
            if(fields){IDiaSymbol* field=nullptr;while(fields->Next(1,&field,&got)==S_OK&&got){
                LONG off=0;DWORD kind=0;IDiaSymbol* ft=nullptr;field->get_dataKind(&kind);HRESULT hr=field->get_offset(&off);field->get_type(&ft);
                if(!firstField)std::cout<<",";firstField=false;
                std::cout<<"{\"name\":"<<quote(name(field))<<",\"type\":"<<quote(type(ft))<<",\"offset\":"<<(hr==S_OK?std::to_string(off):"null")<<",\"data_kind\":"<<kind;
                DWORD location=0,bit=0;ULONGLONG bits=0;field->get_locationType(&location);
                if(location==LocIsBitField&&field->get_bitPosition(&bit)==S_OK&&field->get_length(&bits)==S_OK)
                    std::cout<<",\"bit_position\":"<<bit<<",\"bit_length\":"<<bits;
                std::cout<<"}";
                if(ft)ft->Release();field->Release();}fields->Release();}
            std::cout<<"],\"bases\":[";
            IDiaEnumSymbols* bases=nullptr;udt->findChildren(SymTagBaseClass,nullptr,nsNone,&bases);bool firstBase=true;
            if(bases){IDiaSymbol* base=nullptr;while(bases->Next(1,&base,&got)==S_OK&&got){
                LONG off=0;ULONGLONG size=0;base->get_offset(&off);base->get_length(&size);
                if(!firstBase)std::cout<<",";firstBase=false;
                std::cout<<"{\"name\":"<<quote(name(base))<<",\"offset\":"<<off<<",\"size\":"<<size<<"}";base->Release();}bases->Release();}
            std::cout<<"]}";udt->Release();}es->Release();
    }
    std::cout<<"]}\n";global->Release();session->Release();ds->Release();FreeLibrary(dll);CoUninitialize();return 0;
}
