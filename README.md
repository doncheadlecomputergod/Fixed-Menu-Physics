# Fixed Menu Physics

This is my first mod which I made to fix an annoying bug; with "unlock fps" set to a high value, the orientation of some icons in the main menu (wave, ship, ufo, swing) completely breaks and looks terrible. The logo for this mod shows what happens to the wave due to this bug. I also wanted a way to filter what icons show up, so I added some settings as well. 

I just fixed it by running the MenuGameLayer:: on a fixed 240 Hz step similar to regular gameplay. I capped it at 32 steps per frame and reset the accumulator if the cap is hit.

For the filter settings, resetPlayer is hooked with VeryLate to aid in compatibility. resetPlayer will retry up to 40 times to replace the icon, then default to hiding it and disabling destroyPlayer. I added compatibility specifically for more icons and more menu icons.

I hardcoded some icons as unobtainable in order to find and remove them easily since they're unreleased gauntlet, wraith code, or event key icons that could be made obtainable at any time. I fetched the ItemInfoPopup and searched for 2.21 icons to make them unobtainable.

# KNOWN ISSUES

There's a relatively rare bug where robots at specifically 1x speed will not display their walk animation before jumping. Most of the time they jump before even entering the screen so you won't see this for the most part.

# AI
AI was used to help understand/fix code and search for syntax.