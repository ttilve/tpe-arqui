TPE Arquitectura de Computadoras - ITBA

Kernel de 64 bits basado en x64BareBones (https://github.com/alejoaquili/x64BareBones),
con shell, juego Snake y Kernel Cracker.

Documentacion (carpeta Docs/):

  Docs/manual.md     Manual de usuario: como crear el contenedor de Docker, compilar,
                     correr en QEMU, grabar el pendrive y usar cada comando.
  Docs/informe.md    Informe tecnico: diseno, pros y contras, aspectos tecnicos.
  Docs/syscalls.md   Syscalls (int 80h): numeros, argumentos y retornos.

Resumen rapido (detalle en Docs/manual.md):

  docker run -d -v "$PWD":/root/tpe --name tps -it agodio/itba-so:2.0    (una sola vez)
  ./compile.sh && docker exec tps chown -R $(id -u):$(id -g) /root/tpe
  ./run.sh

La imagen booteable queda en Image/x64BareBonesImage.img.
