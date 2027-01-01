// Test harness only. No compiled UI or game asset is shipped with F3dialog.
import flash.Lib;
import flash.geom.ColorTransform;
import flash.display.Loader;
import flash.events.Event;
import flash.net.URLRequest;

class Fixture {
    static function check(ok:Bool, why:String) {
        if (!ok) throw new flash.errors.Error(why);
    }
    static function main() {
        var stock = new Loader();
        Lib.current.addChild(stock);
        stock.contentLoaderInfo.addEventListener(Event.COMPLETE, function(_) {
            var root:Dynamic = stock.content;
            var menu:Dynamic = root.Menu_mc;
            var holder:Dynamic = menu.FadeHolder_mc;
            var slots:Array<Dynamic> = [holder.Question, holder.Neutral, holder.Negative, holder.Positive];
            var calls:Array<Int> = [];
            var target:Dynamic = null;
            Layout.init(root);
            menu.BGSCodeObj = {
                registerObjects:function(a,b,x,y,status) {
                    target = y;
                    check(status==holder.SpeechChallengeAnim_mc, "registered tint source");
                    check(target==holder.Question && target.bUseShadedBackground, "registered shade target");
                    check(x==holder.Neutral && x.bUseShadedBackground==false, "unshaded confirmation target");
                },
                onButtonRelease:function(i:Int) { calls.push(i); },
                OnSpeechChallengeAnimComplete:function() {}
            };
            menu.onCodeObjCreate();
            menu.SetPlatform(0,false);
            menu.EnableMenu();
            var lines = ["My Pip-Boy? OK.", "No, thanks.",
                "Could you head to Sanctuary and see if the others need anything before we leave for Diamond City? I need to know what to bring.",
                "Would you like to trade?"];
            function open() {
                for (i in 0...4) menu.SetButtonText(i,lines[i]);
                menu.ShowButtonHelp();
            }
            // The original caption extends past the list on the first page.
            lines[3]=lines[2];
            open();
            var hud:Dynamic = null;
            var actions = ["MultiActivateY","MultiActivateX","MultiActivateB","MultiActivateA"];
            function select(i:Int) {
                check(menu.ProcessUserEvent(actions[i],true), "press");
                menu.ProcessUserEvent(actions[i],false);
            }
            function press(e:Event) {
                e.stopImmediatePropagation();
                select(hud.choices.selectedIndex);
            }
            var skillPage=true;
            var green=[0.07,1.0,0.08], yellow=[0.94,1.0,0.22], red=[1.0,0.0,0.0], white=[1.0,1.0,1.0];
            var tints=[green,yellow,green,red];
            function checkRGB(c:ColorTransform,rgb:Array<Float>,label:String) {
                check(Math.abs(c.redMultiplier-rgb[0])<0.01 && Math.abs(c.greenMultiplier-rgb[1])<0.01 &&
                    Math.abs(c.blueMultiplier-rgb[2])<0.01,label);
            }
            function checkTints(active:Bool) {
                for (i in 0...4) {
                    var row:Dynamic=hud.choices.GetClipByIndex(i);
                    var c:ColorTransform=row.textField.transform.colorTransform;
                    var expected=active && i%2==0 ? 0.65 : 1.0;
                    check(Math.abs(c.redMultiplier-expected)<0.01 && Math.abs(c.greenMultiplier-expected)<0.01 &&
                        Math.abs(c.blueMultiplier-expected)<0.01 && c.alphaMultiplier==1, "text tint "+i);
                    var bar:ColorTransform=row.border.transform.colorTransform;
                    bar.concat(row.transform.colorTransform);
                    checkRGB(bar,active && skillPage ? tints[i] : white,"entry and undimmed highlight "+i);
                }
            }
            function highlight(index:Int):Float {
                var row:Dynamic=hud.choices.GetClipByIndex(index);
                var field:flash.text.TextField=row.textField;
                check(row.border.alpha>0 && field.getTextFormat(0,1).color==0, "black text on highlight");
                checkTints(true);
                return row.border.alpha;
            }
            function checkStyle(field:flash.text.TextField, original:String) {
                check(field.text==original,"caption only, original case "+field.text);
                var fmt=field.getTextFormat(0,field.text.length);
                check(fmt.font=="$MAIN_Font" && fmt.size==20 && fmt.align==flash.text.TextFormatAlign.CENTER,"centred native loot type");
            }
            var slotBounds:flash.geom.Rectangle=null;
            function populate(?overrideLine:String, overrideIndex:Int=3) {
                var entries = [];
                for (i in 0...4) {
                    var button:Dynamic = slots[i].Holder.Button_mc;
                    var original=lines[3-i];
                    check(button.textField_tf.text==original.toUpperCase(),"native uppercase caption");
                    if (overrideLine!=null && i==overrideIndex) original=overrideLine;
                    var styled=Layout.caption(original);
                    entries.push({text:styled});
                }
                var list:Dynamic = hud.choices;
                Layout.resize(root,hud,800);
                list.border.height = 440;
                list.selectedIndex = -1;
                list.entryList = entries;
                list.InvalidateData();
                check(list.itemsShown == 4, "four replies");
                var width=320;
                for (i in 0...4) {
                    var field:flash.text.TextField=list.GetClipByIndex(i).textField;
                    if (field.numLines!=1) width=800;
                    else width=Std.int(Math.max(width,Math.min(800,(Std.int(field.textWidth)+52)&~1)));
                }
                if (width<800) Layout.resize(root,hud,width);
                for (i in 0...4) {
                    var row:Dynamic=list.GetClipByIndex(i);
                    checkStyle(row.textField,overrideLine!=null && i==overrideIndex ? overrideLine : lines[3-i]);
                    check(row.textField.maxScrollV==1 && (width==800 || row.textField.numLines==1), "no extra wrapping");
                    check(Math.abs(row.border.width-width+24)<0.2, "hit area follows width");
                }
                var height:Float = list.shownItemsHeight;
                // Simulate the wheel tints. The native renderer is absent here.
                var rgb= skillPage ? green : [0.15,0.51,0.93];
                var source:Dynamic=holder.SpeechChallengeAnim_mc;
                source.transform.colorTransform=new ColorTransform(rgb[0],rgb[1],rgb[2],0);
                for (i in 0...4) {
                    var scale=i%2==0 ? 0.4 : 1.0;
                    var tint=skillPage ? tints[i] : rgb;
                    slots[i].transform.colorTransform=new ColorTransform(scale*tint[0],scale*tint[1],scale*tint[2],0);
                }
                if (skillPage) Layout.skill_show(root,hud,height,width);
                else Layout.show(root,hud,height,width);
                slotBounds=list.GetClipByIndex(1).getBounds(root);
                checkTints(true);
                var colour:ColorTransform=list.transform.colorTransform;
                colour.concat(hud.transform.colorTransform);
                colour.concat(target.transform.colorTransform);
                checkRGB(colour,skillPage ? white : rgb,"inherit RGB once");
                var frame:ColorTransform=hud.getChildAt(1).transform.colorTransform;
                frame.concat(hud.transform.colorTransform);
                frame.concat(target.transform.colorTransform);
                checkRGB(frame,rgb,"brackets keep HUD colour");
                check(colour.alphaMultiplier==1 && frame.alphaMultiplier==1 && target.alpha==1 &&
                    source.alpha==0, "full Flash alpha before native HUD compositing");
                var bounds:flash.geom.Rectangle = target.getBounds(holder);
                var rows:flash.geom.Rectangle = list.getBounds(holder);
                Lib.trace("width "+width+" height "+height+" rows "+rows+" bounds "+bounds);
                check(Math.abs(rows.left-bounds.left-12)<0.2 && Math.abs(bounds.right-rows.right-12)<0.2,
                    "side padding");
                check(Math.abs(rows.top-bounds.top-7)<0.2 && Math.abs(bounds.bottom-rows.bottom-7)<0.2,
                    "vertical padding");
                check(bounds.containsRect(hud.getBounds(holder)), "full list inside registered area");
                check(Math.abs(bounds.x+width/2)<0.2 && Math.abs(bounds.bottom-180)<2, "dialogue position");
                check(hud.numChildren==2 && list.parent==hud && hud.bShowBrackets &&
                    hud.bracketLineWidth==2 && hud.bracketCornerLength==10 && hud.BracketStyle=="vertical",
                    "native thin brackets");
                check(hud.parent==target && target.visible && target.mouseChildren, "live target");
                check(Math.abs(bounds.width-width)<2 && Math.abs(bounds.height-height-14)<3, "fitted target");
            }
            var usedAlpha:Float=0;
            function checkConfirmation(original:String) {
                var row:Dynamic=hud.choices.GetClipByIndex(1);
                var plain:Dynamic=holder.Neutral;
                check(!plain.mouseChildren && hud.choices.selectedIndex==1, "confirmation is read only");
                check(target.alpha==0 && hud.parent==plain && plain.alpha==1 && plain.visible && !hud.bShowBrackets,
                    "only the unshaded control is active");
                var tint:ColorTransform=row.transform.colorTransform;
                tint.concat(plain.transform.colorTransform);
                checkRGB(tint,skillPage ? yellow : [0.15,0.51,0.93],"confirmation tint");
                checkStyle(row.textField,original);
                check(highlight(1)==usedAlpha, "same selection bar");
                for (i in 0...4)
                    check(hud.choices.GetClipByIndex(i).scaleY==(i==1 ? 1 : 0), "only selected row");
                var bounds:flash.geom.Rectangle=plain.getBounds(Lib.current);
                var chosen:flash.geom.Rectangle=row.getBounds(root);
                check(Math.abs(chosen.x-slotBounds.x)<.1 && Math.abs(chosen.y-slotBounds.y)<.1 &&
                    Math.abs(chosen.width-slotBounds.width)<.1 && Math.abs(chosen.height-slotBounds.height)<.1,
                    "same slot, width and wrapping after selection");
                check(Math.abs(bounds.height-row.height*hud.scaleY)<2, "no frame around highlight");
                Lib.trace("confirmation "+bounds);
            }
            var focusRows:Array<Int>=[];
            var t=0, clicked=0;
            var firstHeight:Float = 0, firstWidth:Float = 0;
            Lib.current.addEventListener(Event.ENTER_FRAME, function tick(_) {
                t++;
                if (t==15) Layout.load(root);
                if (t<16) return;
                if (hud==null) {
                    var src:Dynamic = holder.f3Source.content;
                    if (src==null || holder.f3Loot.content==null) return;
                    check(holder.f3Loot.content.stage==null, "HUD remains off stage");
                    check(src.stage==null, "workshop remains off stage");
                    if (!src.CaravanList_mc.initialized) {
                        check(t<80, "offstage init");
                        return;
                    }
                    Layout.bind(root,press,function(event:Event) {
                        focusRows.push(holder.f3Hud.choices.selectedIndex);
                    });
                    hud=holder.f3Hud;
                    populate();
                    firstHeight=target.height;
                    firstWidth=target.width;
                    var row:Dynamic = hud.choices.GetClipByIndex(1);
                    check(row.textField.numLines>1 && row.textField.maxScrollV==1,"native wrapping");
                    var rect=hud.choices.GetClipByIndex(0).getBounds(Lib.current);
                    Lib.trace("used "+Std.int(rect.x+rect.width/2)+" "+Std.int(rect.y+rect.height/2));
                    rect=row.getBounds(Lib.current);
                    Lib.trace("target "+Std.int(rect.x+rect.width/2)+" "+Std.int(rect.y+rect.height/2));
                }
                if (usedAlpha==0 && hud.choices.selectedIndex==0) {
                    usedAlpha=highlight(0);
                    Lib.trace("used highlighted");
                }
                if (calls.length==0) return;
                if (clicked==0) {
                    check(focusRows.join(",")=="0,1","one focus cue per highlighted row");
                    check(calls.join(",")=="2" && hud.choices.selectedIndex==1,"native click");
                    check(highlight(1)==usedAlpha,"same highlight on new and used replies");
                    var previous:Dynamic=hud.choices.GetClipByIndex(0);
                    check(previous.border.alpha==0 && previous.textField.getTextFormat(3,4).color==0xffffff,
                        "restore used text after moving away");
                    check(target.width==firstWidth && target.height==firstHeight, "stable bounds on hover");
                    checkStyle(hud.choices.GetClipByIndex(1).textField,lines[2]);
                    checkTints(true);
                    clicked=t;
                    menu.HideButtonHelp();
                }
                if (t==clicked+1) {
                    check(slots[1].currentLabel=="slowHideButton","chosen reply");
                    Layout.skill_confirm(root,hud,800);
                }
                if (t>clicked+1 && t<=clicked+34 && !holder.Neutral.visible) Layout.reveal(root);
                if (t==clicked+2 || t==clicked+20) checkConfirmation(lines[2]);
                if (t==clicked+6) menu.SetPlatform(1,false);
                if (t==clicked+20) {
                    check(menu.uiPlatform==1,"controller switch during fade");
                    check(slots[0].Holder.alpha==0 && slots[1].Holder.alpha==1,"independent button timelines");
                }
                if (t==clicked+34)
                    check(slots[1].Holder.alpha>0 && slots[1].Holder.alpha<1,"native fade in progress");
                if (t==clicked+65) {
                    check(slots[1].Holder.alpha==0,"native fade finished");
                    Layout.skill_hide(root,hud);
                    checkRGB(holder.Neutral.transform.colorTransform,yellow,"restore wheel check");
                    checkRGB(hud.frameClip.transform.colorTransform,white,"reset brackets");
                    checkTints(false);
                    skillPage=false;
                    check(target.Holder.Button_mc.y==hud.oldY,"restore wheel position");
                    check(holder.Neutral.alpha==0 && holder.Neutral.Holder.Button_mc.scaleX==1 &&
                        holder.Neutral.Holder.Button_mc.scaleY==1 && holder.Neutral.Holder.Button_mc.y==hud.neutralY,
                        "restore confirmation control");
                    check(Math.abs(target.transform.colorTransform.greenMultiplier-0.4)<0.01,"restore tint");
                    check(hud.parent==null && target.alpha==0 && target.Holder.Button_mc.scaleX==1 && target.Holder.Button_mc.scaleY==1,"hide");
                }
                if (t==clicked+70) {
                    lines[2]="Later.";
                    lines[3]="Trade?";
                    menu.SetPlatform(1,false);
                    open();
                }
                if (t==clicked+86) {
                    populate();
                    check(target.height<firstHeight && Math.abs(target.width-320)<2, "shorter branch");
                    checkStyle(hud.choices.GetClipByIndex(1).textField,"Later.");
                    Layout.confirm(root,hud,320);
                    checkConfirmation("Later.");
                    Layout.hide(root,hud);
                    var longReply=[for (i in 0...9) "We need to head back to the trading post."].join(" ");
                    populate(longReply,1);
                    Layout.confirm(root,hud,800);
                    checkConfirmation(longReply);
                    check(hud.scaleX==1 && hud.scaleY==1,"preserve long reply size");
                    Layout.hide(root,hud);
                    populate("I need to find the trading post first.");
                    var longest:Dynamic=hud.choices.GetClipByIndex(3).textField;
                    check(target.width>320 && target.width<800 && longest.width-longest.textWidth>=6 &&
                        longest.width-longest.textWidth<=8, "fit the longest reply");
                    for (i in 0...4) select(i);
                    check(focusRows.join(",")=="0,1","layout and confirmation stay silent");
                    check(calls.join(",")=="2,3,2,1,0", "controller slots");
                    Lib.trace("HUD passed");
                    Lib.current.removeEventListener(Event.ENTER_FRAME,tick);
                }
            });
        });
        stock.load(new URLRequest("stock.swf"));
    }
}
