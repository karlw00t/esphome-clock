screw_inset = 2.50;
screw_radius = 1.6;
screw_thread = 1.1;

x = 60;
y = 90;
z = 1.75;
$fn = 100;

module post() {
    difference() {
        cylinder(r =2.5, h = 11);
        translate([0,0,9]) {
            cylinder(r =1.5, h = 11.01);
        }
    }
};

module base() {
  cube([x,y,z]);   
  translate([15.6,30.75,0]) {
    divot();
  }
}

module screw_hole() {
        cylinder(r =screw_thread, h = 5, center=true);
        cylinder(r =screw_radius, h = 2, center=true);
}

difference() {
    base();
 
    translate([screw_inset+(screw_radius/2),screw_inset+(screw_radius/2), 0]) {
        screw_hole();
    }
    
    translate([(x-screw_inset)-(screw_radius/2), screw_inset+(screw_radius/2), 0]) {
        screw_hole();
    }
    
    translate([screw_inset+(screw_radius/2),y-screw_inset-(screw_radius/2), 0]) {
        screw_hole();
    }
    
    translate([(x-screw_inset)-(screw_radius/2), y-screw_inset-(screw_radius/2)]) {
        screw_hole();
    }
    
    translate([26,35,-0.01]) {
        cube([29,10,z+0.02]);
    }
    
    
    translate([7-(2.5/2),12-(2.5/2),0]){
        
        translate([7.5,16,-1]) {
            
            cube([6,9,z+2]);
            
        }
        translate([-7,18.25,-1]) {
            cube([15,3.5,z+2]);
            

        }
        translate([10,20,-2]) {

            linear_extrude(height=z+10) circle(r=6, $fn=100);
            linear_extrude(height=z+2.01) circle(r=8.75, $fn=100);
        }
    }
}

module top_edge() {
    cube([1,y-22, 5]);
    translate([0,16,0]) {
        cube([5,8, 5]);
    }
}

translate([11,3,z]) {
   cube([x-22,1, 5]);
}


translate([11,y-4,z]) {
    cube([x-22,1, 5]);
}

translate([3,11,z]) {
   difference() {
       top_edge();
        
       translate([-1,18.25,-1]) {
        cube([15,3.5,3-z]);
       }
   }
}
translate([x-4,11,z]) {
   cube([1,y-22, 5]);
}



translate([7,12,0]){
translate([0,0,z]) {
    post();
}
translate([46,0,z]) {
    post();
}
translate([46,66,z]) {
    post();
}
translate([0,66,z]) {
    post();
}
}





module divot() {
    s_radius = 11;
    scaler = .5;
    difference() {
        scale([1, 1, scaler])   // Stretch it 50% longer on the Y-axis
        sphere(r = s_radius);
        
        scale([1, 1, scaler])   // Stretch it 50% longer on the Y-axis
        sphere(r = s_radius - z+.5);
        
        translate([-s_radius,-s_radius,-s_radius]) {
             cube([2*s_radius,2*s_radius,s_radius]);
        }
        //translate([0,0,-5]) {
        //    linear_extrude(height=z+4) circle(r=6, $fn=100);
        //}
    }
}


