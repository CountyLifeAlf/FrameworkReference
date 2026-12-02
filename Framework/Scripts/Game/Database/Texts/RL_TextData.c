class RL_TextData : JsonApiStruct {
	protected int id = 0;
	protected string recipient, sender, partyName = "", content = "", timestamp = "";

	string GetPartyName() { return partyName; }
	string GetContent() { return content; }
	string GetSender() { return sender; }
	string GetRecipient() { return recipient; }
	string GetTimestamp() { return timestamp; }
	void RL_TextData() {
		RegV("id");
		RegV("recipient");
		RegV("sender");
		RegV("partyName");
		RegV("content");
		RegV("timestamp");
	}
}
