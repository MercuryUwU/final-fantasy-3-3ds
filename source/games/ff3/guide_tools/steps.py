# the story as a list of goals. what | done (flags; | = any of them, f=0 = clear) | when (all) | map x y | options
# options: H only while the goal can be walked to on the present map, A the airship can be used, O optional (World of Ruin, order is free), W only a hint (no pin)
S=r'''Go down into the mine|001||2a 87 12|
Leave by the back door|003||32 55 11|
Stop the guards' leader|004|631,@m033|33 15 40|
King Edgar at Figaro|004||3a 101 42|
Ask upstairs about Edgar|005||39 58 21|
Go back to Edgar's throne|006|3fe=0,00f=0|3a 101 42|
See Kefka at the castle gate|006,008,0de||37 28 57|
Talk to Edgar and Locke|008,0de,10b=0||37 28 15|
Follow Locke to his room|0de,10b=0||3b 82 45|
Talk to the guard outside|10b=0,010||37 24 16|
Cross Mt. Kolts|010||62 23 32|
Talk to Banon, the Returner|011,012||6e 51 50|
Ask Sabin what he thinks|15b,018||6d 26 28|C
Ask Edgar what he thinks|15c,018||6e 52 48|C
Ask Locke what he thinks|15a,018||6e 27 48|C
Give Banon your answer|018||6c 14 49|
Take the raft on Lete River|019||71 31 51|
Get back on the raft|045|01a=0,@m072|72 20 24|C
Get back on the raft|045|01a=0,@m072|72 6 15|C
Ride: go straight or right|045|01a=0|0 0 0|W
Choose a group's story|048|@hub,329|9 5 8|
Choose a group's story|048|@hub,32a|9 11 8|
Choose a group's story|048|@hub,32b|9 8 10|
Steal a merchant's clothes|107,1d0,104|@locke|55 103 51|
Steal the cider at the inn|1d0,107,01c|@locke|4e 75 39|
Cider for the old man|107,01c|@locke|56 28 17|
Steal a merchant's clothes|104,103,01c,@m051,@m053|@locke|55 103 51|
Tell the boy: Courage|1f1,01c|@locke|56 6 10|H
Find Celes in South Figaro|01c|@locke|53 35 14|
Unlock Celes' chains|01d|@locke|53 57 6|
Search the sleeping guard|1d1,01e|@locke|53 59 9|
Wind the old clock|10d,01e|@locke|54 18 49|
Escape through the cave|01e|@locke|46 47 38|
Secret way into Narshe|020|@terra|14 15 57|
Mine route to Arvis' house|021|@terra|1e 66 35|
Cyan: beat their commander|02b|@m078|78 33 59|
Spy on the Imperial Camp|02b|@sabin|75 36 22|
Follow Kefka in the camp|02c|@sabin|75 36 23|
Chase Kefka in the camp|02f,030|@sabin|75 40 33|
Stop Kefka by the river|030|@sabin|75 17 29|
Defend Doma as Cyan|031|@sabin|7b 4 34|
Search Doma for survivors|033|@sabin|7c 28 36|
Help Cyan in the camp|036|@sabin|77 1 23|
Escape from the camp|037|@sabin|77 36 14|
Go through Phantom Forest|038|@sabin|8c 79 11|
Board the train|039|@sabin,038|8c 72 10|
Talk to the ghost behind|17c,182,183,03b|@sabin,03d|91 3 6|H
Go left through the cars|17c,182,183,03b|@sabin,039|0 0 0|W
Climb up and run left|182,183,03b|@sabin,17c|0 0 0|W
Switch: detach the cars|183,03b|@sabin,182|95 28 5|
Engine: shut the left valve|184,03b|@sabin,183|92 7 7|H
Engine: shut the right valve|186,03b|@sabin,183|92 9 7|H
Switch by the chimney|03b|@sabin,184,186|8d 31 7|
Go left to the engine|03b|@sabin,183|0 0 0|W
Jump down Baren Falls|03c|@sabin|9c 12 12|
Jump down Baren Falls|03f|@sabin|9c 10 10|
Buy Dried Meat in Mobliz|2fb,@meat|@sabin|a4 29 48|
Fight on Veldt, feed Gau|2fb|@sabin,@meat|0 0 0|W
Go to Mt. Crescent with Gau|041|@sabin|a7 25 17|
Back into the current|044|@sabin,@m0af|af 43 4|H
Back into the current|044|@sabin,@m0af|af 6 36|H
Go down, the water is gone|044,1f0=0|@sabin,@m0af|af 49 42|H
Find the switch in this cave|044,1f0|@sabin,@m0af|af 55 46|
Dive the Serpent Trench|044|@sabin,@m002|0 0 0|W
Take the ferry in Nikeah|044|@sabin|bb 17 15|
Tell Banon you are ready|046,132||16 20 7|
Stop Kefka on the cliffs|048||16 19 37|
Engine man: move castle|053|10c=0,10b|3d 6 33|
Climb Zozo's tower to Terra|053||e2 81 17|
Take what Ramuh left you|054,31f=0||e2 84 17|
Talk to your friends below|054||e2 82 32|
Impresario in Jidoor's house|32f=0,340,055||d1 117 19|
Read the letter he dropped|340,055||d1 118 25|
Impresario at the Opera|055||ed 60 48|
Ask to try once more|340=0,056,110|113|ed 60 48|
Read the score backstage|056,110||ee 99 18|
On stage: answer 1, 2, 1|111,058|@not0ec|ee 97 7|
Take the flowers|057,111|@m0ec|ec 12 19|H
Dance: Draco, 4 times|057,111|@m0ec|ec 12 14|
Carry the flowers upstairs|111,058|@m0ec|ec 8 9|
Read the letter backstage|058||ee 99 20|
Warn the Impresario|110||e9 15 46|
Far right room: right switch|355=0,05c|110|e8 120 27|
Stop Ultros in the rafters|05c||eb 15 7|
Talk to Setzer|05e||7 12 8|
Man by the crates in Vector|05f,1f0|62b,@m0f2|f2 45 39|H
Climb onto the crate|05f|1f0,@m0f2|f2 43 38|H
Enter Vector's factory|05f||107 41 32|
Talk to Ifrit below|060||108 3 8|
Talk to Ifrit again|068,272,273=0|060|108 3 8|
Talk to Shiva|068,274,273=0|060|108 9 6|
Take Ifrit's Magicite|068,647=0|060|108 3 8|
Take Shiva's Magicite|068,648=0|060|108 9 6|
Find the glass tubes|068||112 10 9|
Take the lift on the right|069||112 20 13|H
Follow Cid|069||110 9 51|
Escape from Vector|06b||f0 52 40|
Go up to the gate|070,06c|@past|d9 32 11|2
Talk to the girl|070,06e|@past,06c|db 46 42|
Find the girl past the gate|070,06f|@past,06e|da 55 34|
Talk to the Elder|070,116|@past,06f|db 40 50|
Talk to the man by the bed|070,117|@past,116|db 47 45|
Run out through the gate|070,118|@past,117|da 56 49|
Talk to Madonna|070|@past,118|da 55 34|
Fly to Zozo, see Terra|070||e2 81 17|A
Meet the Elder in Narshe|076||14 38 51|A
Get Terra from the airship|079,@tina|076|7 58 58|
Wall switch in the cave|079,174|@m180|180 71 15|
Cross to the next bridge|079,175|@m180|180 89 29|
Cross to the next bridge|079,1f3|@m180|180 96 18|
Cross to the next bridge|079,1f4|@m180|180 99 18|
Second wall switch|079,1f5|@m180|180 104 17|
Third wall switch|079,1f6|@m180,1f5|180 112 16|
Reach the Sealed Gate|079||187 8 21|A
Go back to the base|07b||179 7 17|
See the Emperor in Vector|07c||fa 54 16|
Meet the soldiers, then dine|07d||fb 80 20|
Meet Leo, Albrook harbour|085||14c 12 15|
Sleep at Albrook's inn|087||145 56 51|
Meet Leo at the harbour|083,089||14c 12 15|
Talk to Leo on deck|127,089|083|14c 8 13|
Talk to the man in the night|089|083|14c 12 14|
Talk to Locke to go ashore|2e3,08d|089|14c 9 16|
Find Strago in Thamasa|08d||15d 37 18|
Sleep at Thamasa's inn|08e||15a 24 15|
Go to the burning house|08f||157 39 24|
Find Relm in the fire|091||15f 46 53|
Leave Strago's house|092||15d 37 25|
Espers' cave west of town|095||173 15 22|
Look at the statues|097||173 15 20|
Go deeper into the cave|099||177 15 17|
Talk to Leo in Thamasa|09b||155 24 18|
Take 3 people to the island|2bc,0a4|@not18a|6 14 6|A
Step on the odd ground|1f0,2bc,0a4|@m18a|18a 19 12|
Step on the odd ground|1f1,2bc,0a4|@m18a|18a 25 19|
Step on the odd ground|1f2,2bc,0a4|@m18a|18a 40 12|
Step on the odd ground|1f6,2bc,0a4|@m18a|18a 36 28|
Step on the odd ground|1f8,2bc,0a4|@m18a|18a 59 39|
Step on the odd ground|1f9,2bc,0a4|@m18a|18a 82 30|
Step on the odd ground|1fb,2bc,0a4|@m18a|18a 63 28|
Beat the beast on the way|35f=0,2bc,0a4|@m18a|18a 60 15|
Go to the island's far end|2bc,0a4||18a 60 11|A
Run back to the airship!|0a4||189 115 17|
Feed Cid the fish|0b3,0b4,2b7|1d2|18d 100 38|
Feed Cid the fish|0b3,0b4,2b7|1d3|18d 100 38|
Catch the fastest fish|0b3,0b4,2b7,1d2|369|18e 12 11|
Catch the fast fish|0b3,0b4,2b7,1d3|36a|18e 10 13|
Talk to Cid|0b3,0b4,2b7||18d 100 38|
Check on Cid|0b2,2b7,372,28a,2f5|0b4|18d 100 38|
Go up to the north cliff|2b7,372,28a,2f5|0b2|18f 10 9|
Leave the island by raft|2b7,28a,2f5||18d 85 51|
Find the child: 6 minutes|28b,28a,2f5|28c|137 117 12|
Take the child outside|28a,2f5|28b|137 123 61|
Go into the house in Tzen|28a,2f5||131 16 9|
Look for people in Mobliz|28e,291||9e 27 15|
Follow the child down|28f,291|28e|9a 52 57|
Talk to Terra|290,291|28f|9a 50 44|
Go out, something is wrong|291|290|9a 52 58|
Talk to all thieves (cafe)|0a7,0ab||ac 26 32|C
Talk to all thieves (cafe)|0a8,0ab||ac 27 32|C
Talk to all thieves (cafe)|0a9,0ab||ac 27 34|C
Talk to all thieves (cafe)|0aa,0ab||ac 23 35|C
Talk to Gerad in Nikeah|0ac,378,0c6||a9 20 46|
Take the ship with Gerad|0ac,0c6||bb 17 4|
See Gerad in South Figaro|37f,123,0c6||4c 88 11|
Follow Gerad to the cave|123,0c6|37f|5a 55 31|
Follow Gerad to Figaro|0c6||40 29 16|
Pull the lever to go up|0c7|0c6|3d 5 35|
Castle: go to Kohlingen|106=0,2f9,0cb||3d 6 33|
Setzer, Kohlingen's pub|2f9||bf 23 15|
Search Darill's Tomb|0cb||129 8 10|
Tomb: switch on the wall|2b1,0cd||12b 28 43|
Tomb: second switch|2b3,0cd|2b1|12c 61 33|
Tomb: third switch|2b8,0cd|2b3|12c 76 10|
Tomb: switch by the turtle|2b5,2b2,0cd|2b8|12c 70 8|
Read Darill's gravestone|2b2,0cd|2b8|12b 100 14|
Follow Setzer down|0cd|@m12d|12d 28 6|
Reach the tomb's bottom|0cd||12b 100 7|
Dream: find friend one|@fa,179|@m13d|13d 17 46|
Dream: find friend two|@fb,179|@m13d|13d 27 52|
Dream: the three brothers|179|@m13d|13d 46 55|
Dream train: go left|0da,@m140,@m13f,@m07d,@m07e|191|8f 38 8|W
Dream: through the mine|0da,@m07d,@m07e|191|13f 14 25|
Beat Wrexsoul at the throne|0da|191|7e 25 11|
Cyan: Lola in Maranda|294,0d2||c4 55 51|AO
Read Lola's letter|295,0d2|294|c4 54 50|AO
Talk to Lola again|296,0d2|295|c4 55 51|AO
Send her reply by pigeon|298,0d2|296|11c 23 9|AO
Buy Rust-Rid in Zozo|1db,0d2|298|dd 43 29|AO
Cyan on Mt. Zozo|0d2|1db|b4 44 55|AO
Help Terra in Mobliz|0be|291|9e 27 15|AO
See Terra in the cellar|292,0bf|0be|96 40 52|AO
Go up, fight the monster|0bf|292|96 40 50|AO
Veldt cave: the switch|16e,199||161 43 16|AO
Friend in the Veldt cave|199||161 59 18|AO
Fight on the Veldt for Gau|2fb||1 215 86|AO
Look in on Thamasa again|196,19f|0a3,199|158 22 46|AO
Go out of Thamasa again|19f|0a3,196|158 23 48|AO
Owzer's: light the lamp|251,253,0d9||d1 118 14|AO
Look at the lady's picture|252,253,0d9|251|d1 99 30|AO
Fight for Owzer's painting|253,0d9|252|d0 75 14|AO
Take the stone on the shelf|240,0d9|253|d0 80 14|AO
Relm in Owzer's house|0d9||d0 80 14|AO
Get Relm from the airship|0ba,@relm|2f8|c 10 49|AO
Strago: Fanatics' Tower|0ba|2f8,@relm|16a 8 12|AO
Locke in the Phoenix Cave|0d7||139 6 53|AO
Mog in Narshe's mine|2fa||2c 121 46|AO
Frozen Esper, Narshe cliffs|29e,07e|2fa|23 9 14|AO
Get Mog from the airship|07e,@mog|29e|c 13 49|AO
Down the hole: the carving|27a,07e|29e,@mog|11b 57 15|AO
Umaro, by the carving|07e|29e,@mog|11b 59 13|AO
Get eaten by a Zone Eater|0d4,@m114,@m115,@m116,@m117,@m118||1 237 48|AO
Gogo: in the Zone Eater|0d4||116 8 5|AO
Get Cyan from the airship|0da,@cyan|0d2|c 53 35|AO
Take 4 people to Doma|0da,@four|0d2,@cyan|c 53 35|AO
Sleep in Doma with Cyan|0da|0d2,@four,@not07e|7b 4 12|AO
Land on Kefka's Tower|029||1 137 197|AO
Beat the statue Doom|072|029|163 64 12|AC
Beat the statue Goddess|073|029|162 12 32|AC
Beat the statue Poltergeist|074|029|14e 30 16|AC
Bring all groups to Kefka|07f|029|14e 34 53|A
'''
def parse():
    o=[]
    for l in S.strip().split('\n'):
        a=l.split('|'); assert len(a)==5,l
        m,x,y=a[3].split(); o.append(dict(what=a[0],done=[c for c in a[1].split(',') if c],when=[c for c in a[2].split(',') if c],m=int(m,16),x=int(x),y=int(y),o=a[4]))
    return o
