#include "bitmap/texturepacker.h"

CTexturePacker::CTexturePacker(int width, int height, int gap)
    : m_PixelGap(gap), m_PageWidth(width), m_PageHeight(height)
{
    Clear();
}

CTexturePacker::~CTexturePacker() = default;

void CTexturePacker::Clear()
{
    m_Tree.RemoveAll();
    const auto root = m_Tree.Alloc();
    m_Tree.SetRoot(root);
    m_Tree[root] = TreeEntry_t{ { 0, 0, m_PageWidth, m_PageHeight }, false };
}

bool CTexturePacker::IsLeaf(int node)
{
    const auto child = m_Tree.FirstChild(node);
    return child == m_Tree.InvalidIndex() || m_Tree.NextSibling(child) == m_Tree.InvalidIndex();
}

bool CTexturePacker::IsLeftChild(int parent, int child)
{
    return m_Tree.FirstChild(parent) == child;
}

bool CTexturePacker::IsRightChild(int parent, int child)
{
    return !IsLeftChild(parent, child);
}

int CTexturePacker::InsertRect(const Rect_t &rect, int node)
{
    if (node == -1)
        node = m_Tree.Root();
    // Check before narrowing the public int index to the tree's 16-bit index.
    if (node < 0 || node >= m_Tree.InvalidIndex() || !m_Tree.IsValidIndex(node) ||
        rect.width <= 0 || rect.height <= 0 || m_PixelGap < 0)
        return -1;

    if (!IsLeaf(node))
    {
        const auto left = m_Tree.FirstChild(node);
        const auto right = m_Tree.NextSibling(left);
        const int result = InsertRect(rect, left);
        return result != -1 ? result : InsertRect(rect, right);
    }

    // Copy before allocating children: tree growth may relocate its storage.
    const Rect_t available = m_Tree[node].rc;
    if (m_Tree[node].bInUse || rect.width > available.width || rect.height > available.height)
        return -1;
    if (rect.width == available.width && rect.height == available.height)
    {
        m_Tree[node].bInUse = true;
        return node;
    }

    const int dw = available.width - rect.width;
    const int dh = available.height - rect.height;
    TreeEntry_t first = { available, false }, second = { available, false };
    if (dw > dh)
    {
        first.rc.width = rect.width;
        const long long x = static_cast<long long>(available.x) + rect.width + m_PixelGap;
        if (x > 0x7fffffff) return -1;
        second.rc.x = static_cast<int>(x);
        second.rc.width = dw - m_PixelGap;
    }
    else
    {
        first.rc.height = rect.height;
        const long long y = static_cast<long long>(available.y) + rect.height + m_PixelGap;
        if (y > 0x7fffffff) return -1;
        second.rc.y = static_cast<int>(y);
        second.rc.height = dh - m_PixelGap;
    }
    if (m_Tree.Count() > m_Tree.InvalidIndex() - 2)
        return -1;
    const auto left = m_Tree.InsertChildAfter(node, m_Tree.InvalidIndex(), first);
    m_Tree.InsertChildAfter(node, left, second);
    return InsertRect(rect, left);
}

bool CTexturePacker::RemoveRect(int node)
{
    if (node < 0 || node >= m_Tree.InvalidIndex() || !m_Tree.IsValidIndex(node))
        return false;
    m_Tree[node].bInUse = false;
    const auto parent = m_Tree.Parent(node);
    if (IsLeaf(node) && parent != m_Tree.InvalidIndex())
    {
        const auto sibling = IsLeftChild(parent, node) ? m_Tree.NextSibling(node) : m_Tree.FirstChild(parent);
        if (sibling != m_Tree.InvalidIndex() && IsLeaf(sibling) && !m_Tree[sibling].bInUse)
        {
            // Match the original single-level coalescing and free-list order.
            m_Tree.Remove(node);
            m_Tree.Remove(sibling);
        }
    }
    return true;
}
