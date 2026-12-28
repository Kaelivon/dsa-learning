/*
 * AVL 树实现，基于 BSTree 提供自平衡插入和删除操作
 * 使用栈跟踪路径，便于回溯进行旋转平衡
 * 插入和删除均实现自平衡，保持树的高度平衡
 */

#pragma once

#include "BSTree.h"
#include "BinTree.h"
#include <algorithm>
#include <expected>
#include <optional>
#include <stack>
#include <utility>

template <typename Elem>
class AVLTree
{
public:
    // 显式构造函数确保组合关系明确
    explicit AVLTree(BSTree<Elem>& bst);
public:
    // 普通成员函数
    // insert 返回 expected 处理插入失败，noexcept 保证不抛异常
    std::expected<BinNode<Elem>*, const char*> insert(const Elem& value) noexcept;
    // remove 实现 AVL 删除平衡，处理多种情况并调整平衡
    bool remove(const Elem& x) noexcept;
private:
    // 私有成员函数
    // height 返回 -1 表示空节点，便于平衡因子计算
    int height(BinNode<Elem>* r) const noexcept;
    // 旋转函数实现 AVL 四种旋转，保持平衡
    void LLrotate(std::unique_ptr<BinNode<Elem>>& slot) noexcept;
    void RRrotate(std::unique_ptr<BinNode<Elem>>& slot) noexcept;
    void LRrotate(std::unique_ptr<BinNode<Elem>>& slot) noexcept;
    void RLrotate(std::unique_ptr<BinNode<Elem>>& slot) noexcept;
    // 更新高度使用递归 max，避免手动计算错误
    void updateHeight(BinNode<Elem>* node) noexcept;
    // 使用栈返回父节点路径，便于删除时平衡调整
    std::optional<std::stack<BinNode<Elem>*>> get_findx_parent(const Elem& x) noexcept;
private:
    // 组合 BSTree 复用 BST 操作
    BSTree<Elem>& m_bst;
};

template <typename Elem>
inline AVLTree<Elem>::AVLTree(BSTree<Elem>& bst) : m_bst(bst)
{
}

template <typename Elem>
inline std::expected<BinNode<Elem>*, const char*> AVLTree<Elem>::insert(const Elem& value) noexcept
{
    // 使用栈记录插入路径，便于回溯平衡
    BinTree<Elem>& bt = m_bst.get_bt();
    std::unique_ptr<BinNode<Elem>> temp(bt.make_node());
    if (!temp)
    {
        return std::unexpected("内存分配失败");
    }
    temp->data = value;
    BinNode<Elem>* p = bt.get_root();
    if (!p)
    {
        bt.root_reset(temp.release());
        return bt.get_root();
    }
    std::stack<BinNode<Elem>*> path;
    BinNode<Elem>* parent = nullptr;
    while (p)
    {
        path.push(p);
        parent = p;
        if (value > p->data)
        {
            p = p->right.get();
        }
        else if (value < p->data)
        {
            p = p->left.get();
        }
        else
        {
            return std::unexpected("不能有相同的节点元素");
        }
    }
    BinNode<Elem>* result = nullptr;
    if (value > parent->data)
    {
        parent->right = std::move(temp);
        result = parent->right.get();
    }
    else
    {
        parent->left = std::move(temp);
        result = parent->left.get();
    }
    // 回溯路径更新高度并检查平衡
    while (!path.empty())
    {
        BinNode<Elem>* node = path.top();
        path.pop();
        BinNode<Elem>* par = path.empty() ? nullptr : path.top();
        updateHeight(node);
        // 检查平衡因子，触发相应旋转
        std::unique_ptr<BinNode<Elem>>& slot =
            !par ? bt.root_ref() : (par->left.get() == node ? par->left : par->right);
        int bf = height(node->left.get()) - height(node->right.get());
        if (bf >= 2)
        {
            if (value < node->left->data)
            {
                LLrotate(slot);
            }
            else
            {
                LRrotate(slot);
            }
        }
        else if (bf <= -2)
        {
            if (value > node->right->data)
            {
                RRrotate(slot);
            }
            else
            {
                RLrotate(slot);
            }
        }
    }
    return result;
}

template <typename Elem>
inline bool AVLTree<Elem>::remove(const Elem& x) noexcept
{
    // remove 实现 AVL 删除，处理多种情况并进行平衡调整
    std::optional<std::stack<BinNode<Elem>*>> op(get_findx_parent(x));
    if (!op)
    {
        return false;
    }
    std::stack<BinNode<Elem>*> st(op.value());
    BinNode<Elem>* parent = st.empty() ? nullptr : st.top();
    BinNode<Elem>* node = nullptr;
    BinTree<Elem>& bt = m_bst.get_bt();
    if (!parent)
    {
        node = bt.get_root();
    }
    else
    {
        node = parent->data > x ? parent->left.get() : parent->right.get();
    }
    if (!node)
    {
        return false;
    }
    // 处理两子节点情况，用左子树最大替换
    if (node->left && node->right)
    {
        BinNode<Elem>* max_parent = node;
        BinNode<Elem>* max_node = node->left.get();
        while (max_node->right)
        {
            st.push(max_parent);
            max_parent = max_node;
            max_node = max_node->right.get();
        }
        st.push(max_parent);
        node->data = max_node->data;
        if (max_parent == node)
        {
            node->left = std::move(max_node->left);
        }
        else
        {
            max_parent->right = std::move(max_node->left);
        }
    }
    else
    {
        std::unique_ptr<BinNode<Elem>> child;
        if (node->left)
        {
            child = std::move(node->left);
        }
        else if (node->right)
        {
            child = std::move(node->right);
        }
        bool is_root = st.empty();
        bool is_left = !is_root && parent->left.get() == node;
        std::unique_ptr<BinNode<Elem>>& slot(is_root ? bt.root_ref()
                                                     : (is_left ? parent->left : parent->right));
        slot = std::move(child);
    }
    // 回溯更新高度并进行平衡调整
    while (!st.empty())
    {
        BinNode<Elem>* temp = st.top();
        st.pop();
        BinNode<Elem>* p = st.empty() ? nullptr : st.top();
        updateHeight(temp);
        std::unique_ptr<BinNode<Elem>>& slot(!p ? bt.root_ref()
                                                : (p->left.get() == temp ? p->left : p->right));
        int bf = height(temp->left.get()) - height(temp->right.get());
        if (bf >= 2)
        {
            if (height(temp->left->left.get()) >= height(temp->left->right.get()))
            {
                LLrotate(slot);
            }
            else
            {
                LRrotate(slot);
            }
        }
        else if (bf <= -2)
        {
            if (height(temp->right->right.get()) >= height(temp->right->left.get()))
            {
                RRrotate(slot);
            }
            else
            {
                RLrotate(slot);
            }
        }
    }
    return true;
}

template <typename Elem>
inline int AVLTree<Elem>::height(BinNode<Elem>* r) const noexcept
{
    // 返回 -1 表示空节点，便于平衡因子计算（左高-右高）
    return !r ? -1 : r->height;
}

template <typename Elem>
inline void AVLTree<Elem>::LLrotate(std::unique_ptr<BinNode<Elem>>& slot) noexcept
{
    // LL 旋转：左子树左边过高，通过右旋恢复平衡
    BinNode<Elem>* node = slot.release();
    BinNode<Elem>* new_root = node->left.release();
    node->left = std::move(new_root->right);
    new_root->right.reset(node);
    updateHeight(node);
    updateHeight(new_root);
    slot.reset(new_root);
}

template <typename Elem>
inline void AVLTree<Elem>::RRrotate(std::unique_ptr<BinNode<Elem>>& slot) noexcept
{
    // RR 旋转：右子树右边过高，通过左旋恢复平衡
    BinNode<Elem>* node = slot.release();
    BinNode<Elem>* new_root = node->right.release();
    node->right = std::move(new_root->left);
    new_root->left.reset(node);
    updateHeight(node);
    updateHeight(new_root);
    slot.reset(new_root);
}

template <typename Elem>
inline void AVLTree<Elem>::LRrotate(std::unique_ptr<BinNode<Elem>>& slot) noexcept
{
    // LR 旋转：左子树右边过高，先左旋再右旋
    BinNode<Elem>* node = slot.get();
    RRrotate(node->left);
    LLrotate(slot);
}

template <typename Elem>
inline void AVLTree<Elem>::RLrotate(std::unique_ptr<BinNode<Elem>>& slot) noexcept
{
    // RL 旋转：右子树左边过高，先右旋再左旋
    BinNode<Elem>* node = slot.get();
    LLrotate(node->right);
    RRrotate(slot);
}

template <typename Elem>
inline void AVLTree<Elem>::updateHeight(BinNode<Elem>* node) noexcept
{
    // 使用 std::max 确保高度正确计算，避免手动 max 错误
    node->height = std::max(height(node->left.get()), height(node->right.get())) + 1;
}

template <typename Elem>
inline std::optional<std::stack<BinNode<Elem>*>>
AVLTree<Elem>::get_findx_parent(const Elem& x) noexcept
{
    // 返回栈包含从根到父节点的路径，便于删除时平衡调整
    BinTree<Elem>& bt = m_bst.get_bt();
    BinNode<Elem>* current = bt.get_root();
    if (current && current->data == x)
    {
        return std::stack<BinNode<Elem>*>();
    }
    std::stack<BinNode<Elem>*> st;
    BinNode<Elem>* parent = nullptr;
    while (current)
    {
        parent = current;
        if (x > current->data)
        {
            current = current->right.get();
        }
        else if (x < current->data)
        {
            current = current->left.get();
        }
        else
        {
            return st;
        }
        st.push(parent);
    }
    return std::nullopt;
}