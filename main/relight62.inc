    // Use the geometric face for the light boundary. Grain and wet-film
    // normals already shape the narrow highlights in reflection44.
    float sun62=clearDay59(p);
    if(sun62>0. && (m<=2 || m==9)){
        float key62=saturate(beam*(.12+1.46*saturate(dot(N,L))));
        float lee62=1.-key62;
        float dry62=sun62*(1.-.79*w)*(metal?.46:1.);
        // Keep the cool skylight along the sheer. Recesses, the lower
        // strakes and faces screened by canvas see less of the vault.
        float vault62=ao*up*(.38+.62*exposed)*E.ambient;
        float shade62=lee62*(1.13-.38*vault62-.27*shade44.through);
        col*=1.+dry62*(key62*float3(.225,.121,.020)-shade62*float3(.305,.27,.185));
        col+=dry62*lee62*vault62*(.48+grazing)*float3(.014,.041,.077);
    }
