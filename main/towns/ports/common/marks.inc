// 招牌是哪座建筑：图号除以 37 的余数，欧式、日式、中式各占一段。小港缺行会、王宫时次序会变，所以认图号不认次序
static int facilityIndex(uint64_t serial){return lb_pic(serial,LB_MARKS);}
