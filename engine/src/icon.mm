#include "hud.h"
int main(){@autoreleasepool{
 [NSApplication sharedApplication];
 auto b=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:nil pixelsWide:1024 pixelsHigh:1024 bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
 [NSGraphicsContext saveGraphicsState];[NSGraphicsContext setCurrentContext:[NSGraphicsContext graphicsContextWithBitmapImageRep:b]];
 overlay::Hud art;art.cg=NSGraphicsContext.currentContext.CGContext;
 CGContextTranslateCTM(art.cg,0,1024);CGContextScaleCTM(art.cg,1,-1);
 auto shape=[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(74,74,876,876) xRadius:206 yRadius:206];
 [shape addClip];
 // Leather sorting hat, drawn from the folded profile of the reference.
 auto ctx=art.cg;
 auto pen=[&](const char *s){
    CGFloat x=0,y=0;char op;double a,b,c,d,e,f;int n;
    CGContextBeginPath(ctx);
    while(sscanf(s," %c%n",&op,&n)==1){
      s+=n;
      if(op=='Z'){CGContextClosePath(ctx);continue;}
      if(op=='C'){
         if(sscanf(s,"%lf%lf%lf%lf%lf%lf%n",&a,&b,&c,&d,&e,&f,&n)!=6)abort();
         CGContextAddCurveToPoint(ctx,a,b,c,d,e,f);
      }else{
         if(sscanf(s,"%lf%lf%n",&a,&b,&n)!=2)abort();
         if(op=='M')CGContextMoveToPoint(ctx,a,b);else CGContextAddLineToPoint(ctx,a,b);
      }
      s+=n;
    }
 };
 auto stroke=[&](const char*s,unsigned col,float width,float alpha=1.f){
    pen(s);CGContextSetStrokeColorWithColor(ctx,overlay::color(col,alpha).CGColor);
    CGContextSetLineWidth(ctx,width);CGContextStrokePath(ctx);
 };
 auto wash=[&](const char*s,unsigned a,unsigned b,int x,int y,int u,int v){
    CGContextSaveGState(ctx);pen(s);CGContextClip(ctx);
    NSArray *palette=@[(__bridge id)overlay::color(a).CGColor,(__bridge id)overlay::color(b).CGColor];
    auto gradient=CGGradientCreateWithColors(nil,(__bridge CFArrayRef)palette,nil);
    CGContextDrawLinearGradient(ctx,gradient,{CGFloat(x),CGFloat(y)},{CGFloat(u),CGFloat(v)},3);
    CGGradientRelease(gradient);CGContextRestoreGState(ctx);
 };
 CGContextSetLineJoin(ctx,kCGLineJoinRound);CGContextSetLineCap(ctx,kCGLineCapRound);
 art.rect(0,0,1024,1024,0x061226);
 for(int j=0;j<160;j++)art.dot(511,453,621-3*j,0x289eaf,.008);
 art.ring(512,515,345,0xf5c381,.51,3);art.ring(512,515,357,0xf5c381,.3,1.8);
 const char* brim="M 344 602 C 256 616 164 600 138 671 C 117 732 203 837 345 872 C 524 925 802 856 876 720 C 934 601 828 532 723 564 C 591 605 467 574 344 602 Z";
 const char* hat="M 303 660 C 324 614 293 582 339 532 C 343 504 320 467 367 398 C 370 378 360 367 380 324 C 397 286 404 201 478 154 C 531 126 561 177 613 156 C 655 142 700 173 730 185 C 750 194 721 214 682 213 C 618 215 562 258 535 236 C 557 295 613 326 631 376 C 642 403 664 406 656 432 C 645 464 666 493 695 540 C 709 568 687 587 717 628 C 731 650 718 702 661 725 C 563 776 339 752 303 660 Z";
 CGContextSaveGState(ctx);
 CGContextSetShadowWithColor(ctx,{3,-17},19,overlay::color(0x020612,.88).CGColor);
 wash(brim,0x693419,0x170d13,496,585,525,884);
 stroke(brim,0x260e0b,16);
 CGContextRestoreGState(ctx);
 wash(brim,0xd79752,0x3a1a18,228,616,359,865);
 stroke(brim,0xfdda96,6,.9);
 wash("M 166 683 C 254 556 321 750 509 745 C 679 760 818 478 878 621 C 838 546 762 721 644 776 C 351 908 182 687 166 683 Z",0x180c0c,0x80421e,458,690,487,816);
 wash("M 370 854 C 706 922 811 569 878 639 C 878 684 828 783 747 809 C 695 842 502 882 370 854 Z",0xf6b96c,0x70321c,823,654,695,860);
 stroke("M 163 673 C 247 583 281 729 493 763 C 746 776 776 549 857 610",0x260d0c,15,.6);
 stroke("M 172 706 C 208 827 440 904 650 834 C 723 818 830 739 860 676",0xffc377,4,.53);
 CGFloat dash[]={9,11};CGContextSetLineDash(ctx,0,dash,2);
 stroke("M 174 725 C 242 849 486 905 686 834 C 757 800 836 745 862 678",0xffdc99,4,.86);
 CGContextSetLineDash(ctx,0,nil,0);
 stroke(hat,0x190c0c,18);
 wash(hat,0xe1a65c,0x49231a,408,376,685,431);
 CGContextSaveGState(ctx);pen(hat);CGContextClip(ctx);
 wash("M 310 742 L 304 349 L 476 150 C 384 339 496 399 415 552 C 390 622 428 660 488 724 Z",0x77391d,0x211018,435,352,329,507);
 wash("M 483 155 C 524 156 600 199 731 188 C 636 207 571 286 525 234 Z",0x241210,0x894a28,524,225,671,181);
 stroke("M 477 157 C 492 202 511 226 546 252",0x3b1b18,17);
 stroke("M 477 164 C 506 232 536 240 566 301",0xffce84,6,.83);
 wash("M 441 237 C 491 239 604 333 618 379 C 568 304 458 313 441 237 Z",0x522617,0xa36031,494,283,535,312);
 stroke("M 436 287 C 449 337 539 339 572 383",0x8c4a26,11);
 stroke("M 439 297 C 469 333 531 353 545 365",0xf8bd73,5,.83);
 wash("M 370 429 C 358 383 442 324 547 438 C 482 531 455 475 353 528 Z",0x140b11,0x67341f,459,427,420,517);
 wash("M 556 446 C 593 435 622 394 654 398 L 681 515 C 636 482 591 484 556 446 Z",0x15080e,0x773c23,604,448,630,504);
 wash("M 346 422 C 407 285 516 425 545 424 C 522 488 470 380 408 395 C 390 391 359 415 346 422 Z",0xf2b76a,0x653017,432,357,485,441);
 stroke("M 381 388 C 450 331 511 432 546 429",0xffd487,7,.87);
 stroke("M 569 444 C 610 423 617 367 651 392",0xbe773a,20);
 stroke("M 565 435 C 603 405 621 362 646 390",0xf2b263,6);
 wash("M 349 537 C 449 491 520 491 547 439 C 590 499 606 482 693 528 L 652 558 L 511 554 L 358 586 Z",0xd2924d,0x64321e,502,494,542,556);
 stroke("M 375 550 C 422 532 517 518 546 477",0xefad63,8,.59);
 wash("M 362 604 C 426 514 599 527 687 542 C 646 537 568 581 507 582 C 453 582 403 587 362 604 Z",0x0a060b,0x291114,504,541,544,590);
 stroke("M 365 589 C 421 523 573 513 671 536",0xf7b968,6,.79);
 stroke("M 387 604 C 471 570 563 608 660 557",0xffbf71,7,.69);
 wash("M 311 577 C 373 695 610 659 711 583 L 724 706 C 640 823 337 761 285 673 Z",0x261012,0x79401e,488,638,469,735);
 stroke("M 318 592 C 377 688 605 679 694 592",0xf4ad62,9,.88);
 stroke("M 324 634 C 391 713 615 719 707 625",0x321510,22,.8);
 stroke("M 314 626 C 410 711 616 694 700 620",0xc3773d,8);
 stroke("M 333 670 C 425 733 616 735 703 655",0xf1b562,7,.64);
 for(int i=0;i<18500;i++)art.dot(292+439*dice(i+4),141+625*dice(852+i*3),.6f+1.03f*dice(i+31),i%2?0xffdc90:0x240f0c,.082);
 CGContextRestoreGState(ctx);
 stroke(hat,0xffdf99,4.6,.71);
 stroke("M 348 506 C 322 451 378 409 380 356 C 414 236 441 153 496 153",0xffe4a2,6,.89);
 [NSGraphicsContext restoreGraphicsState];
 [[b representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:@"bin/crest.png" atomically:YES];
}}
