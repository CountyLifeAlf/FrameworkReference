//! Main controller component for a collapsible tree view widget.
//! Nodes expand/collapse in place with indentation showing hierarchy.
class RL_TreeViewComponent : ScriptedWidgetComponent
{
	// Layout resource for tree node elements
	[Attribute("{08B4B054DE9C969E}UI/Layouts/TreeView/RL_TreeNodeElement.layout", UIWidgets.ResourceNamePicker, "Tree node element layout", "layout")]
	protected ResourceName m_sNodeElementLayout;
	
	// Widget name for the list container
	[Attribute("TreeList")]
	protected string m_sListContainerName;
	
	// Root widget reference
	protected Widget m_wRoot;
	
	// Container for tree node elements
	protected VerticalLayoutWidget m_wListContainer;
	
	// All root-level nodes
	protected ref array<ref RL_TreeNodeData> m_aRootNodes;
	
	// All currently visible element components (in display order)
	protected ref array<ref RL_TreeNodeElementComponent> m_aVisibleElements;
	
	// Currently focused element index
	protected int m_iFocusedIndex;
	
	// Widget name counter for unique naming
	protected int m_iWidgetNameCounter;
	
	// Event invokers
	ref ScriptInvoker m_OnNodeSelected = new ScriptInvoker();     // (RL_TreeViewComponent tree, RL_TreeNodeData node) - Leaf node selected
	ref ScriptInvoker m_OnNodeExpanded = new ScriptInvoker();     // (RL_TreeViewComponent tree, RL_TreeNodeData node) - Node expanded
	ref ScriptInvoker m_OnNodeCollapsed = new ScriptInvoker();    // (RL_TreeViewComponent tree, RL_TreeNodeData node) - Node collapsed
	ref ScriptInvoker m_OnNavigatedBack = new ScriptInvoker();    // (RL_TreeViewComponent tree) - Back pressed with nothing to collapse
	ref ScriptInvoker m_OnNodeFocusChanged = new ScriptInvoker(); // (RL_TreeViewComponent tree, RL_TreeNodeData node) - Node focus changed
	
	override void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);
		
		m_wRoot = w;
		m_aRootNodes = new array<ref RL_TreeNodeData>();
		m_aVisibleElements = new array<ref RL_TreeNodeElementComponent>();
		m_iFocusedIndex = -1;
		m_iWidgetNameCounter = 0;
		
		// Find the list container
		m_wListContainer = VerticalLayoutWidget.Cast(w.FindAnyWidget(m_sListContainerName));
		
		if (!m_wListContainer)
		{
			Print("[RL_TreeViewComponent] Warning: Could not find TreeList container widget", LogLevel.WARNING);
		}
	}
	
	//! Add a root-level node to the tree
	void AddRootNode(RL_TreeNodeData node)
	{
		if (!node)
			return;
		
		m_aRootNodes.Insert(node);
	}
	
	//! Add multiple root-level nodes
	void AddRootNodes(array<ref RL_TreeNodeData> nodes)
	{
		if (!nodes)
			return;
		
		foreach (RL_TreeNodeData node : nodes)
		{
			AddRootNode(node);
		}
	}
	
	//! Clear all nodes from the tree
	void ClearNodes()
	{
		m_aRootNodes.Clear();
		ClearVisibleElements();
	}
	
	//! Build/rebuild the entire visible tree based on expanded states
	void RebuildVisibleList()
	{
		ClearVisibleElements();
		
		// Recursively add all visible nodes starting from roots
		foreach (RL_TreeNodeData rootNode : m_aRootNodes)
		{
			AddNodeAndVisibleChildren(rootNode, 0);
		}
		
		// Set up navigation between elements
		SetupNavigation();
	}
	
	//! Recursively add a node and its visible children to the list
	protected void AddNodeAndVisibleChildren(RL_TreeNodeData node, int depth)
	{
		if (!node)
			return;
		
		// Create element for this node
		RL_TreeNodeElementComponent element = CreateNodeElement(node, depth);
		
		// If this node is expanded, add its children
		if (node.IsExpanded() && node.HasChildren())
		{
			array<ref RL_TreeNodeData> children = node.GetChildren();
			foreach (RL_TreeNodeData child : children)
			{
				AddNodeAndVisibleChildren(child, depth + 1);
			}
		}
	}
	
	//! Create a visual element for a node
	protected RL_TreeNodeElementComponent CreateNodeElement(RL_TreeNodeData node, int depth)
	{
		if (!m_wListContainer || !node)
			return null;
		
		// Create the widget from layout
		Widget elementWidget = GetGame().GetWorkspace().CreateWidgets(m_sNodeElementLayout, m_wListContainer);
		if (!elementWidget)
		{
			Print(string.Format("[RL_TreeViewComponent] Failed to create node element widget from: %1", m_sNodeElementLayout), LogLevel.ERROR);
			return null;
		}
		
		// Set unique name for navigation
		string widgetName = GetUniqueWidgetName();
		elementWidget.SetName(widgetName);
		
		// Find and configure the component
		RL_TreeNodeElementComponent comp = RL_TreeNodeElementComponent.Cast(elementWidget.FindHandler(RL_TreeNodeElementComponent));
		if (!comp)
		{
			Print("[RL_TreeViewComponent] Failed to find RL_TreeNodeElementComponent on created widget", LogLevel.ERROR);
			elementWidget.RemoveFromHierarchy();
			return null;
		}
		
		// Set node data with depth for indentation
		comp.SetNodeData(node, depth);
		
		// Subscribe to events
		comp.m_OnNodeClicked.Insert(OnNodeClicked);
		comp.m_OnNodeFocused.Insert(OnNodeFocused);
		
		// Add to visible elements
		m_aVisibleElements.Insert(comp);
		
		return comp;
	}
	
	//! Clear all visible elements from the list
	protected void ClearVisibleElements()
	{
		// Remove widgets
		if (m_wListContainer)
		{
			while (m_wListContainer.GetChildren())
			{
				m_wListContainer.GetChildren().RemoveFromHierarchy();
			}
		}
		
		// Clear element references
		m_aVisibleElements.Clear();
		m_iFocusedIndex = -1;
	}
	
	//! Set up navigation rules between visible elements
	protected void SetupNavigation()
	{
		int count = m_aVisibleElements.Count();
		
		for (int i = 0; i < count; i++)
		{
			Widget currentWidget = m_aVisibleElements[i].GetRootWidget();
			
			if (i > 0)
			{
				Widget prevWidget = m_aVisibleElements[i - 1].GetRootWidget();
				currentWidget.SetNavigation(WidgetNavigationDirection.UP, WidgetNavigationRuleType.EXPLICIT, prevWidget.GetName());
			}
			
			if (i < count - 1)
			{
				Widget nextWidget = m_aVisibleElements[i + 1].GetRootWidget();
				currentWidget.SetNavigation(WidgetNavigationDirection.DOWN, WidgetNavigationRuleType.EXPLICIT, nextWidget.GetName());
			}
		}
	}
	
	//! Generate a unique widget name
	protected string GetUniqueWidgetName()
	{
		string name = string.Format("TreeNode_%1_%2", this, m_iWidgetNameCounter);
		m_iWidgetNameCounter++;
		return name;
	}
	
	//! Set focus on the first item in the list
	void SetFocusOnFirstItem()
	{
		if (m_aVisibleElements.IsEmpty())
			return;
		
		Widget firstWidget = m_aVisibleElements[0].GetRootWidget();
		GetGame().GetWorkspace().SetFocusedWidget(firstWidget);
		m_iFocusedIndex = 0;
	}
	
	//! Handle node click event - toggle expand/collapse or select leaf
	protected void OnNodeClicked(RL_TreeNodeElementComponent comp, RL_TreeNodeData node)
	{
		if (!node)
			return;
		
		if (node.HasChildren())
		{
			// Toggle expand/collapse
			ToggleNode(node);
		}
		else
		{
			// Leaf node selected
			if (m_OnNodeSelected) m_OnNodeSelected.Invoke(this, node);
		}
	}
	
	//! Handle node focus event
	protected void OnNodeFocused(RL_TreeNodeElementComponent comp)
	{
		m_iFocusedIndex = m_aVisibleElements.Find(comp);
		
		if (comp && m_OnNodeFocusChanged)
			m_OnNodeFocusChanged.Invoke(this, comp.GetNodeData());
	}
	
	//! Toggle a node's expanded state
	void ToggleNode(RL_TreeNodeData node)
	{
		if (!node || !node.HasChildren())
			return;
		
		if (node.IsExpanded())
		{
			CollapseNode(node);
		}
		else
		{
			ExpandNode(node);
		}
	}
	
	//! Expand a node to show its children
	void ExpandNode(RL_TreeNodeData node)
	{
		if (!node || !node.HasChildren() || node.IsExpanded())
			return;
		
		// Mark as expanded
		node.SetExpanded(true);
		
		// Find the element for this node
		int nodeIndex = FindElementIndex(node);
		if (nodeIndex < 0)
			return;
		
		// Update the expand indicator on the element
		m_aVisibleElements[nodeIndex].UpdateExpandIndicator();
		
		// Get the node's depth
		int depth = GetNodeDepth(node);
		
		// Insert children after this node
		int insertIndex = nodeIndex + 1;
		array<ref RL_TreeNodeData> children = node.GetChildren();
		
		foreach (RL_TreeNodeData child : children)
		{
			InsertNodeAtIndex(child, depth + 1, insertIndex);
			insertIndex++;
			
			// If child is also expanded, insert its children recursively
			if (child.IsExpanded() && child.HasChildren())
			{
				insertIndex = InsertExpandedChildren(child, depth + 1, insertIndex);
			}
		}
		
		// Rebuild navigation
		SetupNavigation();
		
		// Invoke event
		if (m_OnNodeExpanded) m_OnNodeExpanded.Invoke(this, node);
	}
	
	//! Insert expanded children recursively, returns new insert index
	protected int InsertExpandedChildren(RL_TreeNodeData parent, int parentDepth, int insertIndex)
	{
		array<ref RL_TreeNodeData> children = parent.GetChildren();
		
		foreach (RL_TreeNodeData child : children)
		{
			InsertNodeAtIndex(child, parentDepth + 1, insertIndex);
			insertIndex++;
			
			if (child.IsExpanded() && child.HasChildren())
			{
				insertIndex = InsertExpandedChildren(child, parentDepth + 1, insertIndex);
			}
		}
		
		return insertIndex;
	}
	
	//! Insert a node element at a specific index
	protected void InsertNodeAtIndex(RL_TreeNodeData node, int depth, int index)
	{
		if (!m_wListContainer || !node)
			return;
		
		// Create the widget
		Widget elementWidget = GetGame().GetWorkspace().CreateWidgets(m_sNodeElementLayout, m_wListContainer);
		if (!elementWidget)
			return;
		
		// Set unique name
		string widgetName = GetUniqueWidgetName();
		elementWidget.SetName(widgetName);
		
		// Find component
		RL_TreeNodeElementComponent comp = RL_TreeNodeElementComponent.Cast(elementWidget.FindHandler(RL_TreeNodeElementComponent));
		if (!comp)
		{
			elementWidget.RemoveFromHierarchy();
			return;
		}
		
		// Set node data
		comp.SetNodeData(node, depth);
		
		// Subscribe to events
		comp.m_OnNodeClicked.Insert(OnNodeClicked);
		comp.m_OnNodeFocused.Insert(OnNodeFocused);
		
		// Insert into array at correct position
		m_aVisibleElements.InsertAt(comp, index);
		
		// Reorder widget in hierarchy to match array order
		ReorderWidgets();
	}
	
	//! Reorder widgets to match the m_aVisibleElements array order
	protected void ReorderWidgets()
	{
		if (!m_wListContainer)
			return;
		
		// Remove all children temporarily
		array<Widget> widgets = {};
		foreach (RL_TreeNodeElementComponent comp : m_aVisibleElements)
		{
			widgets.Insert(comp.GetRootWidget());
		}
		
		// Re-add in correct order
		foreach (Widget w : widgets)
		{
			m_wListContainer.AddChild(w);
		}
	}
	
	//! Collapse a node to hide its children
	void CollapseNode(RL_TreeNodeData node)
	{
		if (!node || !node.IsExpanded())
			return;
		
		// Find the element for this node
		int nodeIndex = FindElementIndex(node);
		if (nodeIndex < 0)
			return;
		
		// Count descendants BEFORE marking as collapsed (since CountDescendants checks IsExpanded)
		int removeCount = CountDescendants(node);
		
		// Now mark as collapsed
		node.SetExpanded(false);
		
		// Update the expand indicator
		m_aVisibleElements[nodeIndex].UpdateExpandIndicator();
		
		// Remove all descendant elements
		RemoveDescendantElements(nodeIndex + 1, removeCount);
		
		// Rebuild navigation
		SetupNavigation();
		
		// Invoke event
		m_OnNodeCollapsed.Invoke(this, node);
	}
	
	//! Remove a specific number of elements starting from startIndex
	protected void RemoveDescendantElements(int startIndex, int removeCount)
	{
		// Remove elements (always from startIndex since array shifts)
		for (int i = 0; i < removeCount && startIndex < m_aVisibleElements.Count(); i++)
		{
			RL_TreeNodeElementComponent comp = m_aVisibleElements[startIndex];
			Widget w = comp.GetRootWidget();
			if (w)
				w.RemoveFromHierarchy();
			m_aVisibleElements.RemoveOrdered(startIndex);
		}
	}
	
	//! Count visible descendants of a node (node must still be expanded when calling)
	protected int CountDescendants(RL_TreeNodeData node)
	{
		if (!node || !node.HasChildren() || !node.IsExpanded())
			return 0;
		
		int count = 0;
		array<ref RL_TreeNodeData> children = node.GetChildren();
		
		foreach (RL_TreeNodeData child : children)
		{
			count++; // Count the child itself
			count += CountDescendants(child); // Count its descendants if expanded
		}
		
		return count;
	}
	
	//! Find the index of an element by its node data
	protected int FindElementIndex(RL_TreeNodeData node)
	{
		for (int i = 0; i < m_aVisibleElements.Count(); i++)
		{
			if (m_aVisibleElements[i].GetNodeData() == node)
				return i;
		}
		return -1;
	}
	
	//! Get the depth of a node by traversing up to root
	protected int GetNodeDepth(RL_TreeNodeData node)
	{
		int depth = 0;
		RL_TreeNodeData parent = node.GetParent();
		while (parent)
		{
			depth++;
			parent = parent.GetParent();
		}
		return depth;
	}
	
	//! Navigate back - collapse focused node or its parent, or signal back at root
	bool NavigateBack()
	{
		if (m_iFocusedIndex < 0 || m_iFocusedIndex >= m_aVisibleElements.Count())
		{
			if (m_OnNavigatedBack) m_OnNavigatedBack.Invoke(this);
			return false;
		}
		
		RL_TreeNodeData focusedNode = m_aVisibleElements[m_iFocusedIndex].GetNodeData();
		if (!focusedNode)
		{
			if (m_OnNavigatedBack) m_OnNavigatedBack.Invoke(this);
			return false;
		}
		
		// If focused node is expanded, collapse it
		if (focusedNode.IsExpanded())
		{
			CollapseNode(focusedNode);
			return true;
		}
		
		// Otherwise, try to focus and collapse parent
		RL_TreeNodeData parent = focusedNode.GetParent();
		if (parent)
		{
			// Focus the parent
			int parentIndex = FindElementIndex(parent);
			if (parentIndex >= 0)
			{
				Widget parentWidget = m_aVisibleElements[parentIndex].GetRootWidget();
				GetGame().GetWorkspace().SetFocusedWidget(parentWidget);
				m_iFocusedIndex = parentIndex;
				
				// Collapse the parent
				CollapseNode(parent);
				return true;
			}
		}
		
		// At root level with nothing to collapse
		if (m_OnNavigatedBack) m_OnNavigatedBack.Invoke(this);
		return false;
	}
	
	//! Expand all nodes
	void ExpandAll()
	{
		foreach (RL_TreeNodeData root : m_aRootNodes)
		{
			ExpandNodeRecursive(root);
		}
		RebuildVisibleList();
	}
	
	//! Recursively expand a node and all its children
	protected void ExpandNodeRecursive(RL_TreeNodeData node)
	{
		if (!node)
			return;
		
		if (node.HasChildren())
		{
			node.SetExpanded(true);
			foreach (RL_TreeNodeData child : node.GetChildren())
			{
				ExpandNodeRecursive(child);
			}
		}
	}
	
	//! Collapse all nodes
	void CollapseAll()
	{
		foreach (RL_TreeNodeData root : m_aRootNodes)
		{
			CollapseNodeRecursive(root);
		}
		RebuildVisibleList();
	}
	
	//! Recursively collapse a node and all its children
	protected void CollapseNodeRecursive(RL_TreeNodeData node)
	{
		if (!node)
			return;
		
		node.SetExpanded(false);
		if (node.HasChildren())
		{
			foreach (RL_TreeNodeData child : node.GetChildren())
			{
				CollapseNodeRecursive(child);
			}
		}
	}
	
	//! Get currently focused node
	RL_TreeNodeData GetFocusedNode()
	{
		if (m_iFocusedIndex < 0 || m_iFocusedIndex >= m_aVisibleElements.Count())
			return null;
		
		return m_aVisibleElements[m_iFocusedIndex].GetNodeData();
	}
	
	//! Get visible element count
	int GetVisibleCount()
	{
		return m_aVisibleElements.Count();
	}
	
	//! Get root node count
	int GetRootNodeCount()
	{
		return m_aRootNodes.Count();
	}
	
	//! Get root nodes array
	array<ref RL_TreeNodeData> GetRootNodes()
	{
		return m_aRootNodes;
	}
	
	//! Refresh equipped highlight state on all visible elements
	void RefreshEquippedHighlights()
	{
		foreach (RL_TreeNodeElementComponent element : m_aVisibleElements)
		{
			if (!element)
				continue;
			element.UpdateEquippedHighlight();
			element.UpdateStateIndicators();
		}
	}
}
