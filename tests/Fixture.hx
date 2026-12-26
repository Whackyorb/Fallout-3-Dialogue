import flash.Lib;
import flash.display.Loader;
import flash.events.Event;
import flash.net.URLRequest;
import flash.text.TextField;

// Apply the DLL's property writes to the installed movie in a test-only
// player. Supply mock game callbacks and original sample replies.
class Fixture {
    static function check(ok:Bool, message:String):Void {
        if (!ok) { Lib.trace("Failed: " + message); throw new flash.errors.Error(message); }
    }
    static function main():Void {
        var stock = new Loader();
        Lib.current.addChild(stock);
        stock.contentLoaderInfo.addEventListener(Event.COMPLETE, function(_) {
            var host:Dynamic = stock.content;
            check(host.Menu_mc.FadeHolder_mc.Positive != null, "dialogue path before registration");
            Layout.apply(host);
            run(host.Menu_mc);
        });
        stock.load(new URLRequest("stock.swf"));
    }

    static function run(menu:Dynamic):Void {
        var calls:Array<UInt> = [];
        var widgets:Array<Dynamic> = [];
        menu.BGSCodeObj = {
            registerObjects: function(a, b, x, y, status) {
                widgets = [a,b,x,y,status];
            },
            onButtonRelease: function(slot:UInt) {
                calls.push(slot);
                Lib.trace("choice " + slot);
            },
            OnSpeechChallengeAnimComplete: function() Lib.trace("challenge done")
        };
        menu.onCodeObjCreate();
        check(widgets.length == 5 && widgets[4] != null, "registration");
        menu.SetPlatform(0,false);
        menu.EnableMenu();
        var lines = ["All right. I'll take the first watch.",
            "We're not leaving anyone behind. Go back and get them.",
            "You want us to cross that bridge in the dark with no lights, no radio, and a pack of hungry dogs on the other side?",
            "Did you see which way the caravan went?"];
        for (i in 0...4) menu.SetButtonText(i, lines[i]);
        menu.ShowButtonHelp();
        var events = ["MultiActivateA","MultiActivateB","MultiActivateX","MultiActivateY"];
        function verify(controller:Bool) {
            var prev:Float = 0;
            for (slot in [3,2,1,0]) {
                check(widgets[slot].Holder.alpha >= 0.99, "fully shown row");
                var button:Dynamic = widgets[slot].Holder.Button_mc;
                var label:TextField = button.textField_tf;
                var badge:flash.display.MovieClip = button.IconHolderInstance.IconAnimInstance;
                var bounds = label.getBounds(Lib.current);
                var icon = badge.getBounds(Lib.current);
                check(Math.abs(bounds.left - 235) < 0.3, "aligned label " + slot);
                check(Math.abs(icon.x + icon.width / 2 - 201.25) < 0.3, "center icon " + slot);
                check(Math.abs(icon.y + icon.height / 2 - bounds.y - bounds.height / 2) < 1.2, "vertical center " + slot);
                if (slot != 3) check(bounds.top - prev < 9, "no excess space");
                check(button.visible && label.visible, "visible choice " + slot);
                check(bounds.top >= prev && bounds.bottom <= 720, "row bounds");
                check(bounds.top >= 390 && bounds.width <= 820, "compact list");
                check(bounds.left > 0 && bounds.right < 1280, "horizontal bounds");
                check(icon.x > 0 && icon.x < bounds.left, "left icon " + slot);
                check(label.text.toLowerCase() == lines[slot].toLowerCase(), "preview " + slot);
                prev = bounds.bottom;
                if (slot == 2 && lines[2].length > 50) {
                    check(label.numLines > 1 && label.maxScrollV == 1, "line wrapping");
                    if (!controller) Lib.trace("target " + Math.round(bounds.y + bounds.height/2));
                }
            }
        }
        var root = menu.parent;
        var longReply = lines[2];
        var frame = 0;
        Lib.current.addEventListener(Event.ENTER_FRAME, function tick(_) {
            frame++;
            if (frame == 12) Layout.mixed(root);
            if (frame == 18) {
                verify(false);
                lines[2] = "No.";
                menu.SetButtonText(2, lines[2]);
            }
            if (frame == 21) Layout.compact(root);
            if (frame == 24) {
                verify(false);
                lines[2] = longReply;
                menu.SetButtonText(2, lines[2]);
            }
            if (frame == 27) Layout.mixed(root);
            if (frame == 29) {
                verify(false);
                for (i in 0...4) {
                    check(menu.ProcessUserEvent(events[i], true), "press");
                    check(calls.length == i, "early input");
                    menu.ProcessUserEvent(events[i], false);
                    check(calls.length == i+1 && calls[i] == i, "release mapping");
                }
                menu.HideButtonHelp();
            }
            if (frame == 97) {
                for (i in 0...4) check(widgets[i].Holder.alpha == 0, "fade ended");
                // Reuse the same stock menu for a new branch after the question.
                check(calls[3] == 3, "question selected");
                lines = ["I'll wait by the north gate.",
                    "The scouts should stay here.",
                    "We'll take the long way around the ridge, then meet the others at the old water tower before sunrise.",
                    "Who else knows about the crossing?"];
                for (i in 0...4) menu.SetButtonText(i,lines[i]);
                menu.SetPlatform(1,false);
                menu.ShowButtonHelp();
            }
            if (frame == 98) {
                menu.FadeHolder_mc.alpha = 0.4;
                menu.FadeHolder_mc.visible = false;
            }
            if (frame == 99) menu.FadeHolder_mc.alpha = 1;
            if (frame == 107) {
                check(menu.FadeHolder_mc.alpha == 1, "game opacity preserved");
                for (i in 0...4) check(widgets[i].Holder.alpha >= 0.99, "hidden row fade");
                menu.FadeHolder_mc.visible = true;
            }
            if (frame == 112) Layout.pad(root);
            if (frame == 115) {
                verify(true);
                menu.SetPlatform(0,false);
            }
            if (frame == 119) Layout.mixed(root);
            if (frame == 123) {
                verify(false);
                Lib.trace("fixture passed");
            }
            if (calls.length == 5) {
                check(calls[4] == 2, "mouse routing");
                Lib.current.removeEventListener(Event.ENTER_FRAME, tick);
                Lib.trace("click passed");
            }
        });
    }
}
