#pragma once
class WireframeTestMesh : public IMesh {
public:
    struct Vertex { float position[3]; unsigned char color[4]; float uv[8][4]; float tangentS[3], tangentT[3]; };
    Vertex vertices[136]{}; unsigned short indices[448]{}; int expectedVertices=48,expectedIndices=48; int draws=0, unlocks=0; MaterialPrimitiveType_t primitive=MATERIAL_POINTS;
    void Fill(MeshDesc_t &desc) {
        memset(&desc,0,sizeof(desc));
        desc.m_pPosition=vertices[0].position; desc.m_VertexSize_Position=sizeof(Vertex);
        desc.m_pColor=vertices[0].color; desc.m_VertexSize_Color=sizeof(Vertex);
        for(int i=0;i<8;++i) { desc.m_pTexCoord[i]=vertices[0].uv[i];desc.m_VertexSize_TexCoord[i]=sizeof(Vertex); }
        desc.m_pTangentS=vertices[0].tangentS; desc.m_VertexSize_TangentS=sizeof(Vertex);
        desc.m_pTangentT=vertices[0].tangentT; desc.m_VertexSize_TangentT=sizeof(Vertex);
        desc.m_pIndices=indices;desc.m_nIndexSize=1;desc.m_CompressionType=VERTEX_COMPRESSION_NONE;
    }
    int VertexCount() const override { fprintf(stderr,"Unexpected mesh call: VertexCount\n"); std::abort(); }
    VertexFormat_t GetVertexFormat() const override { return VERTEX_POSITION | VERTEX_COLOR; }
    bool IsDynamic() const override { fprintf(stderr,"Unexpected mesh call: IsDynamic\n"); std::abort(); }
    void BeginCastBuffer( VertexFormat_t format ) override { fprintf(stderr,"Unexpected mesh call: BeginCastBuffer\n"); std::abort(); }
    void EndCastBuffer() override { fprintf(stderr,"Unexpected mesh call: EndCastBuffer\n"); std::abort(); }
    int GetRoomRemaining() const override { fprintf(stderr,"Unexpected mesh call: GetRoomRemaining\n"); std::abort(); }
    bool Lock( int nVertexCount, bool bAppend, VertexDesc_t &desc ) override { fprintf(stderr,"Unexpected mesh call: Lock\n"); std::abort(); }
    void Unlock( int nVertexCount, VertexDesc_t &desc ) override { fprintf(stderr,"Unexpected mesh call: Unlock\n"); std::abort(); }
    void Spew( int nVertexCount, const VertexDesc_t &desc ) override { fprintf(stderr,"Unexpected mesh call: Spew\n"); std::abort(); }
    void ValidateData( int nVertexCount, const VertexDesc_t & desc ) override { fprintf(stderr,"Unexpected mesh call: ValidateData\n"); std::abort(); }
    int IndexCount() const override { fprintf(stderr,"Unexpected mesh call: IndexCount\n"); std::abort(); }
    MaterialIndexFormat_t IndexFormat() const override { fprintf(stderr,"Unexpected mesh call: IndexFormat\n"); std::abort(); }
    void BeginCastBuffer( MaterialIndexFormat_t format ) override { fprintf(stderr,"Unexpected mesh call: BeginCastBuffer\n"); std::abort(); }
    bool Lock( int nMaxIndexCount, bool bAppend, IndexDesc_t &desc ) override { fprintf(stderr,"Unexpected mesh call: Lock\n"); std::abort(); }
    void Unlock( int nWrittenIndexCount, IndexDesc_t &desc ) override { fprintf(stderr,"Unexpected mesh call: Unlock\n"); std::abort(); }
    void ModifyBegin( bool bReadOnly, int nFirstIndex, int nIndexCount, IndexDesc_t& desc ) override { fprintf(stderr,"Unexpected mesh call: ModifyBegin\n"); std::abort(); }
    void ModifyEnd( IndexDesc_t& desc ) override { fprintf(stderr,"Unexpected mesh call: ModifyEnd\n"); std::abort(); }
    void Spew( int nIndexCount, const IndexDesc_t &desc ) override { fprintf(stderr,"Unexpected mesh call: Spew\n"); std::abort(); }
    void ValidateData( int nIndexCount, const IndexDesc_t &desc ) override { fprintf(stderr,"Unexpected mesh call: ValidateData\n"); std::abort(); }
    IMesh* GetMesh() override { fprintf(stderr,"Unexpected mesh call: GetMesh\n"); std::abort(); }
    void SetPrimitiveType( MaterialPrimitiveType_t type ) override { primitive=type; }
    void Draw( int nFirstIndex = -1, int nIndexCount = 0 ) override { if(nFirstIndex!=-1 || nIndexCount!=0) std::abort(); ++draws; }
    void SetColorMesh( IMesh *pColorMesh, int nVertexOffset ) override { fprintf(stderr,"Unexpected mesh call: SetColorMesh\n"); std::abort(); }
    void Draw( CPrimList *pLists, int nLists ) override { fprintf(stderr,"Unexpected mesh call: Draw\n"); std::abort(); }
    void CopyToMeshBuilder( int iStartVert, int nVerts, int iStartIndex, int nIndices, int indexOffset, CMeshBuilder &builder ) override { fprintf(stderr,"Unexpected mesh call: CopyToMeshBuilder\n"); std::abort(); }
    void Spew( int nVertexCount, int nIndexCount, const MeshDesc_t &desc ) override { fprintf(stderr,"Unexpected mesh call: Spew\n"); std::abort(); }
    void ValidateData( int nVertexCount, int nIndexCount, const MeshDesc_t &desc ) override { fprintf(stderr,"Unexpected mesh call: ValidateData\n"); std::abort(); }
    void LockMesh( int nVertexCount, int nIndexCount, MeshDesc_t &desc, MeshBuffersAllocationSettings_t *pSettings = 0 ) override { if(nVertexCount!=expectedVertices || nIndexCount!=expectedIndices) std::abort(); Fill(desc); }
    void ModifyBegin( int nFirstVertex, int nVertexCount, int nFirstIndex, int nIndexCount, MeshDesc_t& desc ) override { fprintf(stderr,"Unexpected mesh call: ModifyBegin\n"); std::abort(); }
    void ModifyEnd( MeshDesc_t& desc ) override { fprintf(stderr,"Unexpected mesh call: ModifyEnd\n"); std::abort(); }
    void UnlockMesh( int nVertexCount, int nIndexCount, MeshDesc_t &desc ) override { if(nVertexCount!=expectedVertices || nIndexCount!=expectedIndices) std::abort(); ++unlocks; }
    void ModifyBeginEx( bool bReadOnly, int nFirstVertex, int nVertexCount, int nFirstIndex, int nIndexCount, MeshDesc_t &desc ) override { fprintf(stderr,"Unexpected mesh call: ModifyBeginEx\n"); std::abort(); }
    void SetFlexMesh( IMesh *pMesh, int nVertexOffset ) override { fprintf(stderr,"Unexpected mesh call: SetFlexMesh\n"); std::abort(); }
    void DisableFlexMesh() override { fprintf(stderr,"Unexpected mesh call: DisableFlexMesh\n"); std::abort(); }
    void MarkAsDrawn() override { fprintf(stderr,"Unexpected mesh call: MarkAsDrawn\n"); std::abort(); }
    Vector4D modulation;int modulatedDraws=0;
    void DrawModulated( const Vector4D &diffuseModulation, int nFirstIndex = -1, int nIndexCount = 0 ) override { if(nFirstIndex!=-1 || nIndexCount!=0)std::abort();modulation=diffuseModulation;++modulatedDraws; }
    unsigned int ComputeMemoryUsed() override { fprintf(stderr,"Unexpected mesh call: ComputeMemoryUsed\n"); std::abort(); }
    void * AccessRawHardwareDataStream( uint8 nRawStreamIndex, uint32 numBytes, uint32 uiFlags, void *pvContext ) override { fprintf(stderr,"Unexpected mesh call: AccessRawHardwareDataStream\n"); std::abort(); }
    ICachedPerFrameMeshData *GetCachedPerFrameMeshData() override { fprintf(stderr,"Unexpected mesh call: GetCachedPerFrameMeshData\n"); std::abort(); }
    void ReconstructFromCachedPerFrameMeshData( ICachedPerFrameMeshData *pData ) override { fprintf(stderr,"Unexpected mesh call: ReconstructFromCachedPerFrameMeshData\n"); std::abort(); }
};
