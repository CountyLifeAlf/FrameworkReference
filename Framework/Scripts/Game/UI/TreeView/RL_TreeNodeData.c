//! Data representation for a tree node in RL_TreeViewComponent
//! Supports hierarchical parent/child relationships for nested tree structures
class RL_TreeNodeData
{
	// Display label for the node
	protected string m_sLabel;
	
	// Optional icon imageset path
	protected ResourceName m_sIconImageset;
	
	// Optional icon name within the imageset
	protected string m_sIconName;
	
	// Custom user data attached to this node
	protected ref Managed m_Data;
	
	// Current expanded state (only relevant for nodes with children)
	protected bool m_bExpanded;
	
	// Nesting depth level (0 = root level)
	protected int m_iDepth;
	
	// Parent node reference (null for root nodes)
	protected RL_TreeNodeData m_Parent;
	
	// Child nodes
	protected ref array<ref RL_TreeNodeData> m_aChildren;
	
	// Unique identifier for this node
	protected string m_sId;
	
	// Static counter for generating unique IDs
	protected static int s_iNextId = 0;
	
	//! Constructor
	void RL_TreeNodeData()
	{
		m_aChildren = new array<ref RL_TreeNodeData>();
		m_bExpanded = false;
		m_iDepth = 0;
		m_sId = string.Format("TreeNode_%1", s_iNextId);
		s_iNextId++;
	}
	
	//! Factory method to create a tree node with label
	//! \param label Display text for the node
	//! \param data Optional custom data to attach
	//! \return New tree node instance
	static RL_TreeNodeData Create(string label, Managed data = null)
	{
		RL_TreeNodeData node = new RL_TreeNodeData();
		node.m_sLabel = label;
		node.m_Data = data;
		return node;
	}
	
	//! Factory method to create a tree node with label and icon
	//! \param label Display text for the node
	//! \param iconImageset Path to the imageset resource
	//! \param iconName Name of the icon within the imageset
	//! \param data Optional custom data to attach
	//! \return New tree node instance
	static RL_TreeNodeData CreateWithIcon(string label, ResourceName iconImageset, string iconName, Managed data = null)
	{
		RL_TreeNodeData node = new RL_TreeNodeData();
		node.m_sLabel = label;
		node.m_sIconImageset = iconImageset;
		node.m_sIconName = iconName;
		node.m_Data = data;
		return node;
	}
	
	//! Add a child node to this node
	//! \param child The child node to add
	void AddChild(RL_TreeNodeData child)
	{
		if (!child)
			return;
		
		child.m_Parent = this;
		child.m_iDepth = m_iDepth + 1;
		child.UpdateChildDepths(); // Recursively update children depths
		m_aChildren.Insert(child);
	}
	
	//! Remove a child node from this node
	//! \param child The child node to remove
	//! \return True if child was found and removed
	bool RemoveChild(RL_TreeNodeData child)
	{
		if (!child)
			return false;
		
		int index = m_aChildren.Find(child);
		if (index != -1)
		{
			child.m_Parent = null;
			m_aChildren.Remove(index);
			return true;
		}
		return false;
	}
	
	void ClearChildren()
	{
		if (!m_aChildren) return;
		
		foreach (RL_TreeNodeData child : m_aChildren)
		{
			if (child)
				child.m_Parent = null;
		}
		m_aChildren.Clear();
	}
	
	//! Update depths of all children recursively
	protected void UpdateChildDepths()
	{
		foreach (RL_TreeNodeData child : m_aChildren)
		{
			child.m_iDepth = m_iDepth + 1;
			child.UpdateChildDepths();
		}
	}
	
	//! Check if this node has any children
	//! \return True if node has children
	bool HasChildren()
	{
		return m_aChildren && m_aChildren.Count() > 0;
	}
	
	//! Get the number of children
	//! \return Number of direct children
	int GetChildCount()
	{
		if (!m_aChildren)
			return 0;
		return m_aChildren.Count();
	}
	
	//! Get child at specific index
	//! \param index Index of the child
	//! \return Child node or null if index invalid
	RL_TreeNodeData GetChild(int index)
	{
		if (!m_aChildren || index < 0 || index >= m_aChildren.Count())
			return null;
		return m_aChildren[index];
	}
	
	//! Get all children
	//! \return Array of child nodes
	array<ref RL_TreeNodeData> GetChildren()
	{
		return m_aChildren;
	}
	
	// Getters and Setters
	
	string GetLabel() { return m_sLabel; }
	void SetLabel(string label) { m_sLabel = label; }
	
	ResourceName GetIconImageset() { return m_sIconImageset; }
	void SetIconImageset(ResourceName imageset) { m_sIconImageset = imageset; }
	
	string GetIconName() { return m_sIconName; }
	void SetIconName(string name) { m_sIconName = name; }
	
	bool HasIcon() { return !m_sIconImageset.IsEmpty() && !m_sIconName.IsEmpty(); }
	
	Managed GetData() { return m_Data; }
	void SetData(Managed data) { m_Data = data; }
	
	bool IsExpanded() { return m_bExpanded; }
	void SetExpanded(bool expanded) { m_bExpanded = expanded; }
	
	int GetDepth() { return m_iDepth; }
	
	RL_TreeNodeData GetParent() { return m_Parent; }
	
	string GetId() { return m_sId; }
	
	//! Check if this is a root node (no parent)
	//! \return True if this is a root node
	bool IsRoot()
	{
		return m_Parent == null;
	}
	
	//! Get the root node of this tree
	//! \return The root node
	RL_TreeNodeData GetRoot()
	{
		if (m_Parent)
			return m_Parent.GetRoot();
		return this;
	}
}
