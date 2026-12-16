// Vector controls share the same palette and geometry in the editor and greeter.
auto powerName=[](int id){
    switch(id){
        case 0:return translate("Spegni");
        case 1:return translate("Riavvia");
        case 2:return translate("Sospendi");
        default:return translate("Iberna");
    }
};
auto powerIcon=[&](int id,double x,double y,double size){
    cairo_save(cr);cairo_new_path(cr);cairo_translate(cr,x,y);cairo_scale(cr,size/24,size/24);
    cairo_set_line_width(cr,2);cairo_set_line_cap(cr,CAIRO_LINE_CAP_ROUND);cairo_set_line_join(cr,CAIRO_LINE_JOIN_ROUND);
    auto line=[&](double x,double y,double u,double v){cairo_move_to(cr,x,y);cairo_line_to(cr,u,v);};
    if(id==0){
        cairo_arc(cr,0,1,8.5,-.32*M_PI,1.32*M_PI);line(0,-10,0,0);
    }else if(id==1){
        cairo_arc(cr,0,0,8.5,-.19*M_PI,1.62*M_PI);line(7,-10,7,-4.5);cairo_line_to(cr,1.5,-4.5);
    }else if(id==2){
        cairo_arc(cr,0,0,9,.06*M_PI,1.45*M_PI);
        cairo_curve_to(cr,-5,-1,2,5,9,1.7);cairo_close_path(cr);
    }else{
        cairo_set_line_width(cr,1.7);
        for(int i=0;i<6;i++){
            line(0,0,0,-10);line(-3,-7,0,-4.5);cairo_line_to(cr,3,-7);cairo_rotate(cr,M_PI/3);
        }
    }
    cairo_stroke(cr);cairo_restore(cr);
};
auto powerButton=[&](const ActionRegion& control,const std::string& color){
    auto r=control.rect;
    int id=control.action-10;
    double x=r[0]*width,y=r[1]*height,w=r[2]*width,h=r[3]*height,cx=x+w/2;
    bool hover=state.powerHover==id&&!state.busy&&state.powerConfirm<0;
    double size=std::min({w*.8,h*.64,46*scale}),cy=y+h*.36-(hover?2*scale:0);
    cairo_save(cr);cairo_new_path(cr);
    cairo_arc(cr,cx,cy,size/2,0,2*M_PI);ink(color,hover?.25:.095);cairo_fill_preserve(cr);
    ink(color,hover?.75:.22);cairo_set_line_width(cr,std::max(.7,scale));cairo_stroke(cr);
    ink(color);powerIcon(id,cx,cy,size*(hover?.57:.51));
    auto plain=*style;auto previous=style;
    plain["align"]="center";plain["effect"]="none";plain["tracking"]=0;plain["underline"]=false;
    style=&plain;
    text(powerName(id),x,y+h*.70,w,h*.30,std::min(14*scale,w*.18));
    style=previous;cairo_restore(cr);
};
