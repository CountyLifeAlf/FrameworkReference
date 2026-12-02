[EntityEditorProps(category: "GameScripted/Components", description: "")]
class RL_VehicleModsComponentClass: ScriptComponentClass
{
};

class RL_VehicleModsComponent: ScriptComponent
{
    [Attribute("0", UIWidgets.CheckBox, "Disable the random color preset that is normally applied when this vehicle is purchased from a shop.")]
    protected bool m_bDisableRandomColor;

    protected Vehicle m_vehicle;
    protected SlotManagerComponent m_slotManager;
    
    [RplProp(onRplName: "ApplyStoredColors")]
    protected ref array<string> m_aSlotNames;

    [RplProp(onRplName: "ApplyStoredColors")]
    protected ref array<int> m_aSlotColors;
    
    [RplProp(onRplName: "ApplyStoredColors")]
    protected int m_iBodyColor = -1;
    
    override void OnPostInit(IEntity owner)
    {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		IEntity eOwnerRoot = eOwner.GetRootParent();
		if (!eOwnerRoot || eOwnerRoot.IsDeleted()) return;

        m_vehicle = Vehicle.Cast(eOwnerRoot);
        if (!m_aSlotNames)
            m_aSlotNames = new array<string>();
        if (!m_aSlotColors)
            m_aSlotColors = new array<int>();
            
		GetGame().GetCallqueue().CallLater(ProcessSlotManager, 500);
    }
    
    void ProcessSlotManager()
    {
        m_slotManager = RL_Comp<SlotManagerComponent>.Find(m_vehicle);
        ApplyStoredColors();
    }
    
    bool GetDisableRandomColor()
    {
        return m_bDisableRandomColor;
    }

    EntitySlotInfo GetSlotInfo(string sourceName)
    {
        if (!m_slotManager)
            return null;
            
        array<EntitySlotInfo> slotInfos = {};
        m_slotManager.GetSlotInfos(slotInfos);
        
        foreach (EntitySlotInfo slotInfo : slotInfos)
        {
            if (slotInfo && slotInfo.GetSourceName() == sourceName)
                return slotInfo;
        }
        
        return null;
    }
    
    void SetSlotColorPreview(string sourceName, int argbColor)
    {
        EntitySlotInfo slotInfo = GetSlotInfo(sourceName);
        if (!slotInfo)
            return;
            
        IEntity attachedEntity = slotInfo.GetAttachedEntity();
        if (!attachedEntity)
            return;
            
        ParametricMaterialInstanceComponent matComp = RL_Comp<ParametricMaterialInstanceComponent>.Find(attachedEntity);
        if (!matComp)
            return;
            
        matComp.SetColor(argbColor);
    }
    
    void SetBodyColorPreview(int argbColor)
    {
        if (!m_vehicle)
            return;
            
        ParametricMaterialInstanceComponent matComp = RL_Comp<ParametricMaterialInstanceComponent>.Find(m_vehicle);
        if (!matComp)
            return;
            
        matComp.SetColor(argbColor);
    }
    
    void RequestApplyAllColors(array<string> slotNames, array<int> slotColors, int bodyColor = -1)
    {
        PlayerController playerController = GetGame().GetPlayerController();
        if (!playerController)
            return;
            
        IEntity playerEntity = playerController.GetControlledEntity();
		
        SCR_ChimeraCharacter playerCharacter = SCR_ChimeraCharacter.Cast(playerEntity);
        if (!playerCharacter)
            return;

        RplId vehicleRplId = EPF_NetworkUtils.GetRplId(m_vehicle);
        playerCharacter.SetVehicleColors(vehicleRplId, slotNames, slotColors, bodyColor);
    }
    
    void ApplyColorsWithAuthority(array<string> slotNames, array<int> slotColors, int bodyColor)
    {
        if (!Replication.IsServer())
            return;
        
        m_aSlotNames.Clear();
        m_aSlotColors.Clear();

        if (slotNames && slotColors && slotNames.Count() == slotColors.Count())
        {
            for (int i = 0; i < slotNames.Count(); i++)
            {
                m_aSlotNames.Insert(slotNames[i]);
                m_aSlotColors.Insert(slotColors[i]);
            }
        }
        
        m_iBodyColor = bodyColor;
        Replication.BumpMe();
    }

    void GetColors(out array<string> slotNames, out array<int> slotColors, out int bodyColor) {
        slotNames = m_aSlotNames;
        slotColors = m_aSlotColors;
        bodyColor = m_iBodyColor;
    }
    
    void ApplyColors(array<string> slotNames, array<int> slotColors, int bodyColor)
    {
        if (bodyColor != -1)
        {
            if (m_vehicle)
            {
                ParametricMaterialInstanceComponent matComp = RL_Comp<ParametricMaterialInstanceComponent>.Find(m_vehicle);
                if (matComp)
                    matComp.SetColor(bodyColor);
            }
        }
        
        if (slotNames && slotColors && slotNames.Count() == slotColors.Count())
        {
            for (int i = 0; i < slotNames.Count(); i++)
            {
                string sourceName = slotNames[i];
                int argbColor = slotColors[i];
                
                EntitySlotInfo slotInfo = GetSlotInfo(sourceName);
                if (!slotInfo)
                    continue;
                    
                IEntity attachedEntity = slotInfo.GetAttachedEntity();
                if (!attachedEntity)
                    continue;
                    
                ParametricMaterialInstanceComponent matComp = RL_Comp<ParametricMaterialInstanceComponent>.Find(attachedEntity);
                if (!matComp)
                    continue;
                    
                matComp.SetColor(argbColor);
            }
        }
    }

    void ApplyStoredColors()
    {
        ApplyColors(m_aSlotNames, m_aSlotColors, m_iBodyColor);
    }

    array<ref array<string>> GetSlotsColor()
    {
        array<ref array<string>> result = {};
        if (m_vehicle)
        {
            ParametricMaterialInstanceComponent vehicleMatComp = RL_Comp<ParametricMaterialInstanceComponent>.Find(m_vehicle);
            if (vehicleMatComp)
            {
                int bodyColor = vehicleMatComp.GetColor();
                array<string> bodyTuple = {"body", bodyColor.ToString()};
                result.Insert(bodyTuple);
            }
        }
        
        if (!m_slotManager)
            return result;
            
        array<EntitySlotInfo> slotInfos = {};
        m_slotManager.GetSlotInfos(slotInfos);
        
        foreach (EntitySlotInfo slotInfo : slotInfos)
        {
            if (!slotInfo)
                continue;
                
            IEntity attachedEntity = slotInfo.GetAttachedEntity();
            if (!attachedEntity)
                continue;
                
            ParametricMaterialInstanceComponent matComp = RL_Comp<ParametricMaterialInstanceComponent>.Find(attachedEntity);
            if (!matComp)
                continue;
            
            string slotName = slotInfo.GetSourceName();
            int color = matComp.GetColor();
            
            array<string> tuple = {slotName, color.ToString()};
            result.Insert(tuple);
        }
        
        return result;
    }

    override bool RplSave(ScriptBitWriter writer)
    {
        writer.WriteInt(m_iBodyColor);
        
        int slotCount = 0;
        if (m_aSlotNames && m_aSlotColors && m_aSlotNames.Count() == m_aSlotColors.Count())
            slotCount = m_aSlotNames.Count();
            
        writer.WriteInt(slotCount);
        for (int i = 0; i < slotCount; i++)
        {
            writer.WriteString(m_aSlotNames[i]);
            writer.WriteInt(m_aSlotColors[i]);
        }
        
        return true;
    }

    override bool RplLoad(ScriptBitReader reader)
    {
        reader.ReadInt(m_iBodyColor);

        int slotCount;
        reader.ReadInt(slotCount);

        m_aSlotNames.Clear();
        m_aSlotColors.Clear();

        for (int i = 0; i < slotCount; i++)
        {
            string slotName;
            int slotColor;
            
            reader.ReadString(slotName);
            reader.ReadInt(slotColor);
            
            m_aSlotNames.Insert(slotName);
            m_aSlotColors.Insert(slotColor);
        }
        
        //GetGame().GetCallqueue().CallLater(ApplyStoredColors, 100);
        return true;
    }
}

