// A private stream permutes a curated lexicon. New names never consume a
// simulation draw. Forks retain every name, including those on the replay reel.
const CLANS=['Tide','Veil','Bloom','Ember','Reef'];
const SHADE_NAMES=['Cyan','Violet','Rose','Amber','Jade'];
const SEAS=['Aurelia','Sapphire','Opal Deep','Evenfall','Mirror Sound','The Narrows',
  'Silvermere','Pearl Reach','Selene','Starfall','Saltglass','Quiet Rift','Nacre Bay',
  'Vesper','Iris Shoal','Blue Lantern','Stillwater','Mistral','Ivory Sound','Caldera',
  'Moonwake','Glasswater','Meridian','Solstice','Indigo Bay','Halcyon','Amber Sound'];
const GIVEN=`
Ada Adair Adra Aila Akira Alba Alden Alea Alix Alma Alva Amari Amaya Ami Anka Ari Arlo Asa Aster Astra Auden Aura Aven Ayla Azra
Bala Basil Bay Bela Benji Beryl Bijou Bina Bo Bodhi Bora Bram Bria Briar Brin Bruno
Cal Calla Caro Cass Cedar Cian Cielo Cirra Cleo Coda Cove Cora Cosmo Cyra
Dara Dax Delia Delta Dew Dio Dove Dune Dylan Della Dina Dorian Davi
Echo Eden Elara Elia Elio Ella Elva Elowen Ena Enzo Eos Eris Esme Essi Eva Evren Ezra Eira Eko Enna Emi
Faye Fenn Fern Fia Finn Flora Flynn Freya Fenna Frost Farah Fable Finch Flint Faro
Gale Gaia Gemma Gio Glen Goldie Grace Greer Gus Gwen Gilly Grove
Hana Haven Haze Hazel Hera Hollis Hope Hugo Hal Hira Hale Honey Hoku
Ida Ines Indigo Iona Ira Iris Isla Ivy Izzy Indy Iria Ivo Inka Ilo Ilya
Janus Jay Jess Jori Joy Jude Juno Juniper Jules Jet Jin Jaya Joji
Kai Kairi Kara Kass Keir Kenji Kestrel Kian Kiki Kira Kit Koa Kori Kyra Kavi Kumo Kito Kea
Lake Lana Lark Laurel Leda Leia Lena Leo Lex Lia Lila Lily Lina Lio Liv Lola Lotus Lua Luc Lumi Luna Luz Lyra Lyric
Mae Maia Maple Mara Marin Max Meadow Mel Mika Milo Mina Mira Misty Momo Muna Moss Mako Maris Mabel Moon Miri Misha
Nala Navi Nell Neri Nia Nico Nilo Noah Nora Nori Nova Nyx Nara Nessa Nuri Nile Nao Neve Nola Nyla
Oak Ocean Ode Olive Ollie Onyx Opal Ora Ori Orion Otis Otto Oz Owen Oona Orla Oren Oda
Pax Penn Pia Pico Pippa Poppy Prism Pip Pella Perry Pike Petra Pavo Pepper
Quill Quinn Quest
Rae Rain Reed Remy Rhea Rio Robin Rue Rune Rose Rowan Ruby Rumi Ryder Ria Ren Rin Rook Rosa Rill Ravi
Sage Sana Selah Seren Sia Silas Silva Sky Sol Soma Sora Star Stella Storm Sunny Sylvie Suki Senna Sparrow Sable Shai Sorrel Skyla Sella
Tala Tao Tara Teal Tessa Theo Tilly Toby Tori Tula Twig Tycho Taro Tavi Terra Torin Tova
Uma Uri Ula Umi Una Ulric
Vale Vera Vida Vita Vivi Vela Vero Vega Vali Vika Vanya
Wade Wells Willa Willow Wind Wren Wynn Winter Wesley Wave Wisp
Xena Xavi Xyla
Yara Yoko Yuki Yuna Yasmin Yori Yva Yumi Yuri Yael
Zara Zen Zephyr Zoe Zola Zuri Zane Zinnia Zia Zora
`.trim().split(/\s+/);
const lexicon=[...new Set(GIVEN)].filter(n=>!SEAS.includes(n)&&!CLANS.includes(n));
let namingSeed=0;
const libraries=new Map();
function nameDeck(seed){
  if(libraries.has(seed))return libraries.get(seed);
  const rand=new Stream('names-'+seed),deck=[],left=lexicon.slice();
  // Separate similar onsets, near rhymes and spellings among contemporaries.
  while(left.length){
    let chosen=0,best=Infinity;
    for(let attempt=0;attempt<14;attempt++){
      const idx=rand.int(left.length),name=left[idx];
      let penalty=0;
      for(let i=deck.length-1;i>=Math.max(0,deck.length-42);i--){
        const last=deck[i];
        if(last[0]===name[0]&&i>deck.length-8)penalty+=3;
        if(last.slice(0,2)===name.slice(0,2))penalty+=2;
        if(last.slice(-2)===name.slice(-2))penalty+=2;
        if(last.length===name.length&&last.slice(1)===name.slice(1))penalty+=10;
      }
      if(penalty<best){chosen=idx;best=penalty}
      if(!penalty)break;
    }
    deck.push(left.splice(chosen,1)[0]);
  }
  if(libraries.size>=8)libraries.delete(libraries.keys().next().value);
  libraries.set(seed,deck);return deck;
}
function nameOf(id,seed=namingSeed){
  if(!Number.isInteger(id)||id<=0)return 'Unknown';
  const deck=nameDeck(seed);
  return deck[(id-1)%deck.length];
}
function worldName(seed,archive){
  const used=new Set(archive.map(saved=>saved.name));
  for(let i=0;i<SEAS.length-2;i++){
    const candidate=SEAS[2+(seed+i)%(SEAS.length-2)];
    if(!used.has(candidate))return candidate;
  }
  return 'New sea';
}
