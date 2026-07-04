#include "Cafe/HW/Latte/Renderer/Metal/MetalQuery.h"
#include "Cafe/HW/Latte/Renderer/Metal/MetalRenderer.h"

bool LatteQueryObjectMtl::getResult(uint64& numSamplesPassed)
{
    if (m_commandBuffer && !CommandBufferCompleted(m_commandBuffer))
    {
        // If the query's command buffer is still the current one it hasn't been
        // committed yet. A game may busy-wait on the occlusion result without
        // issuing any further draws, so the deferred commit (RequestSoonCommit)
        // never reaches its threshold and the query can never resolve -> deadlock.
        // Commit it now so the GPU actually executes it and the result becomes ready.
        if (m_mtlr->GetCurrentCommandBuffer() == m_commandBuffer)
            m_mtlr->CommitCommandBuffer();
        return false;
    }

    uint64* resultPtr = m_mtlr->GetOcclusionQueryResultsPtr();

    numSamplesPassed = 0;
    for (uint32 i = m_range.begin; i != m_range.end; i = (i + 1) % MetalRenderer::OCCLUSION_QUERY_POOL_SIZE)
        numSamplesPassed += resultPtr[i];

    return true;
}

LatteQueryObjectMtl::~LatteQueryObjectMtl()
{
    if (m_commandBuffer)
        m_commandBuffer->release();
}

void LatteQueryObjectMtl::begin()
{
    m_range.begin = m_mtlr->GetOcclusionQueryIndex();
    m_mtlr->BeginOcclusionQuery();
}

void LatteQueryObjectMtl::end()
{
    m_range.end = m_mtlr->GetOcclusionQueryIndex();
    m_mtlr->EndOcclusionQuery();

    m_commandBuffer = m_mtlr->GetAndRetainCurrentCommandBufferIfNotCompleted();
    if (m_commandBuffer)
        m_mtlr->RequestSoonCommit();
}
