modded class SCR_NotificationsComponent
{
    // Disable notifications when admins login to game master
    override bool SendToOwner(ENotification id, SCR_NotificationData data = null)
	{
        if(id == ENotification.EDITOR_EDITOR_RIGHTS_ASSIGNED || id == ENotification.EDITOR_ADMIN_RIGHTS_ASSIGNED || id == ENotification.EDITOR_PHOTOMODE_RIGHTS_ASSIGNED || id == ENotification.EDITOR_EDITOR_RIGHTS_REMOVED || id == ENotification.EDITOR_ADMIN_RIGHTS_REMOVED || id == ENotification.EDITOR_PHOTOMODE_RIGHTS_REMOVED || (id >= 703 && id <= 725) || (id == 740 || id == 740))
        {
            return true;
        }
        return super.SendToOwner(id, data);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	override protected void ReceiveSCR_NotificationData(ENotification id, SCR_NotificationData data) {
        if (id == ENotification.COMMANDING_NO_RIGHTS) return;
        if (RL_Utils.IsDedicatedServer()) return;

        super.ReceiveSCR_NotificationData(id, data);
    }
}