Scriptname F3dialogReset Hidden

Function Reset() Global
    MCM.SetModSettingInt("F3dialog", "iFontSize:Main", 100)
    MCM.SetModSettingInt("F3dialog", "iCapitalisation:Main", 0)
    MCM.SetModSettingBool("F3dialog", "bIcons:Main", True)
    MCM.SetModSettingInt("F3dialog", "iSpacing:Main", 0)
    MCM.SetModSettingInt("F3dialog", "iLeft:Main", 15)
    MCM.SetModSettingInt("F3dialog", "iRight:Main", 15)
    MCM.SetModSettingInt("F3dialog", "iBottom:Main", 15)
    MCM.SetModSettingString("F3dialog", "sText:Main", "255,255,255")
    MCM.SetModSettingString("F3dialog", "sHighlight:Main", "255,255,255")
    MCM.SetModSettingString("F3dialog", "sBackground:Main", "9,27,15")
    MCM.SetModSettingString("F3dialog", "sColumn:Main", "20,47,30")
    MCM.RefreshMenu()
EndFunction
