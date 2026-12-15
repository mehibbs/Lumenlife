# How Lumes learn

[Observer guide](Guide.md) · [Research and data](Research.md) · [Build and checks](Build.md)

Follow a Lume, choose **Learn more…** or press **F12**. The sea waits for you. Press **7** for [Light history](Transmission.md), where you can replay a decision with one neighbour’s light hidden. Press **7** again to return. Pick any of the six topics, predict what will happen, then click the bright button or press **Space**. Press it again to undo the experiment. **Left** and **Right** move between topics, **1–6** jump directly and **Esc** takes you back.

Try this with **Meet Brin.cmd**. When the network lights up around Brin, pause with **Space** and open **Learn more…**. Look for the sign of the highlighted connection’s contribution. Can switching a connection off make the sum *bigger*?

![Brin at tick 214. The food signal contributes +0.450 to a sum of +1.541 at memory cell 10.](Images/Lumenlife-Learn-Network.png)

*For Brin at this moment, switching off the food connection leaves +1.091. Try again at another decision. Look for a connection with a negative contribution.*

## What the diagrams show

**1 · Neural nets.** A negative contribution pulls the sum down. Removing it makes the sum rise. The diagram takes a connection from the Lume’s most recent decision, multiplies the signal by its weight and adds the other 41 contributions. Setting one weight to zero changes this calculation only. The sum still has to pass through a nonlinearity and mix with memory before it becomes a cell value. [How a neural layer combines signals](https://d2l.ai/chapter_multilayer-perceptrons/mlp.html)

**2 · Memory.** Press **I** to inspect a Lume, then **F12**. Try making its ten previous memory values zero for one calculation. Each cell loses both the part it carried over directly and the signals it received from previous cells. The same 32 inputs and weights stay in place. A signal such as the previous turn can still tell the network about the past. [Recurrent neural networks](https://d2l.ai/chapter_recurrent-neural-networks/rnn.html)

A name and tick identify a recorded decision. These two diagrams use the weights after the learning update. If there is no suitable decision, including while you are watching a separate lesson replay, they switch to a labelled worked example.

**3 · Reward.** Open the atlas with **A**, then press **F12**. The actor tries a move and the critic estimates future reward. The example keeps a meal and the next forecast fixed. Together they give an updated estimate of 1.00. Raise the earlier forecast from 0.60 to 1.40 and the prediction error flips from +0.40 to −0.40. That error guides changes to the weights involved in earlier decisions. A named Lume’s actual error is a separate reading. [Sutton and Barto, *Reinforcement Learning*, chapters 6 and 13](https://mitpress.mit.edu/9780262039246/reinforcement-learning/)

**4 · Credit.** An eligibility trace keeps a fading record of how past choices involved particular weights. Follow just one contribution. After two intervening decisions the actor retains 0.84², about 71%. After eight, about 25% remains. Other contributions accumulate alongside it. This percentage describes the remaining trace. It cannot tell you the probability of repeating the turn. [Eligibility traces](https://web.stanford.edu/class/psych209/Readings/SuttonBartoRL.pdf#page=269) · [What changing the decay did in Lumenlife](Research.md)

**5 · Imitation.** Open **Watch Zora.cmd** or press **Z** when a lesson is available. Once the replay is ready, press **F12**. The diagram compares the teaching decision in two copies, even if the film is at a different tick. Both pupils get the same sensory input, memory and random draw. One skips the imitation update. Outside a replay, the example uses [Zora and Hal at tick 6,070](Data/6.0/Decision.csv). Zora’s preference moved towards Hal’s turn, yet she turned the other way. A demonstration can guide an action without guaranteeing its outcome. [The replay experiment](Intelligence6.md) · [Learning from demonstrations](https://web.stanford.edu/class/cs237b/pdfs/slide/lecture_12.pdf#page=29)

**6 · Evidence.** Open the pursuit log with **F4**, then press **F12**. The [natural-scene study](LongWatch.md) tested the same adult in the same scene twice with learning held still, once with current weights and once with birth weights. A success means gaining energy in a pursuit within six seconds. The two copies both succeeded in 197 scenes and both failed in 49,354. Only the current weights succeeded in 397, only the birth weights in 394. So 791 outcomes differed, with a net difference of three in 50,342 scenes. Several scenes can come from one sea. The comparison says little about an entire lifetime. [Paired observations](https://www.itl.nist.gov/div898/handbook/prc/section3/prc311.htm) · [Archived counts](Data/7.1/Survey/Forks.csv)

## From the diagram to the code

The [controller](../LumenCore/Core/brain.h) defines the ten memory cells, the reward scaling, the discount and the trace decay. The [implementation notes](Research.md) explain the order of updates and the separate grip controller. These numbers describe this simulation. Other learning systems can use different rules.

Each diagram leaves the pace to the reader and puts a brief explanation next to the picture. The design draws on [Rey and colleagues’ review of segmented instruction](https://doi.org/10.1007/s10648-018-9456-4) and the [Institute of Education Sciences practice guide](https://ies.ed.gov/ncee/WWC/PracticeGuide/1/Published). Those studies did not evaluate Lumenlife.
