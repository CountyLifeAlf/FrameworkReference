AudioSignalResClass {
 Inputs {
  IOPItemInputClass {
   id 1
   name "Offset"
   tl -2 -1
   children {
    2
   }
   valueMax 300000
  }
  IOPItemInputClass {
   id 3
   name "MusicTrackID"
   tl 2 105
   children {
    4
   }
   valueMax 100
  }
  IOPItemInputClass {
   id 7
   name "DJTrackID"
   tl -8 217
   children {
    8
   }
  }
  IOPItemInputClass {
   id 9
   name "BroadcastType"
   tl -26 337
   children {
    10
   }
  }
  IOPItemInputClass {
   id 11
   name "Volume"
   tl -35.558 428.176
   children {
    12
   }
  }
 }
 Outputs {
  IOPItemOutputClass {
   id 2
   name "Offset"
   tl 243 1
   input 1
  }
  IOPItemOutputClass {
   id 4
   name "MusicTrackID"
   tl 251 121
   input 3
  }
  IOPItemOutputClass {
   id 8
   name "DJTrackID"
   tl 252 217
   input 7
  }
  IOPItemOutputClass {
   id 10
   name "BroadcastType"
   tl 244 337
   input 9
  }
  IOPItemOutputClass {
   id 12
   name "Volume"
   tl 241.947 431.957
   input 11
  }
 }
 compiled IOPCompiledClass "{69275328FD20A126}" {
  visited {
   389 390 261 262 133 134 5 6
  }
  ins {
   IOPCompiledIn "{69275328FD20A10B}" {
    data {
     1 2
    }
   }
   IOPCompiledIn "{69275328FD20A11F}" {
    data {
     1 65538
    }
   }
   IOPCompiledIn "{69275328FD20A119}" {
    data {
     1 131074
    }
   }
   IOPCompiledIn "{69275328FD20A165}" {
    data {
     1 196610
    }
   }
  }
  outs {
   IOPCompiledOut "{69275328FD20A175}" {
    data {
     0
    }
   }
   IOPCompiledOut "{69275328FD20A17B}" {
    data {
     0
    }
   }
   IOPCompiledOut "{69275328FD20A179}" {
    data {
     0
    }
   }
   IOPCompiledOut "{69275328FD20A144}" {
    data {
     0
    }
   }
  }
  processed 8
  version 2
 }
 Input_Order {
  ItemDetailListItemClass Offset {
   Name "Offset"
   Id 1
  }
  ItemDetailListItemClass MusicTrackID {
   Name "MusicTrackID"
   Id 3
  }
  ItemDetailListItemClass DJTrackID {
   Name "DJTrackID"
   Id 7
  }
  ItemDetailListItemClass BroadcastType {
   Name "BroadcastType"
   Id 9
  }
  ItemDetailListItemClass Volume {
   Name "Volume"
   Id 11
  }
 }
 Output_Order {
  ItemDetailListItemClass Offset {
   Name "Offset"
   Id 2
  }
  ItemDetailListItemClass MusicTrackID {
   Name "MusicTrackID"
   Id 4
  }
  ItemDetailListItemClass DJTrackID {
   Name "DJTrackID"
   Id 8
  }
  ItemDetailListItemClass BroadcastType {
   Name "BroadcastType"
   Id 10
  }
  ItemDetailListItemClass Volume {
   Name "Volume"
   Id 12
  }
 }
}