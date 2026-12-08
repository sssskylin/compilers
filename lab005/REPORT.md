## Этап 1. Mark-and-Sweep

*код для этого этапа лежит в файле [mark-and-sweep.cpp](./mark-and-sweep.cpp)*

Тестовый граф я построила в `main` и там же провела все тесты. Вот результаты:

```
Before collection:
Heap: 1 2 3 4 5 6 

After collection:
Heap: 1 2 3 4 
Freed objects: 2

All tests passed!
```

1. Для обхода графа используется явный список объектов, а не рекурсивный вызов `mark()` потому, что явный список позволяет избежать переполнения стека вызовов при обработке большого количества объектов или длинных цепочек ссылок. Также он позволяет контролировать порядок обхода и гарантировать, что каждый объект обрабатывается не более одного раза благодаря флагу marked

2. Метки `marked` нужно сбрасывать, чтобы при следующем запуске сборщика все объекты проверялись заново. Иначе объекты, помеченные во время предыдущей сборки, будут ошибочно считаться достижимыми даже после потери всех ссылок на них

3. Пустая ссылка должна пропускаться. Перед обращением к дочернему объекту необходимо проверить, что указатель не равен `nullptr`. Это предотвращает обращение к несуществующему объекту и возникновение ошибок выполнения

## Этап 2. Copying GC

*код для этого этапа лежит в файле [copying_gc.cpp](./copying_gc.cpp)*

Результаты проверок

```
Before collection:
Heap: 1 2 3 4 5 6 

After collection:
Heap: 1 2 3 4 
Roots: 1 

All tests passed!
```

1. Выделение памяти выполняется с помощью `bump pointer`, а не поиска свободного блока в списке, так как это быстрее: увеличить значение указателя это O(1), а искать свободную ячейку - O(n). Также таким образом после сборки свободное пространство получается непрерывным

2. При первом копировании объекта в исходном объекте сохраняется указатель на его новую копию. При повторном обращении сборщик проверяет наличие `forwarding pointer` и использует уже существующий адрес. Это предотвращает создание дубликатов объектов и сохраняет структуру графа ссылок

3. Копирующий сборщик начинает работу с корневых объектов и последовательно обходит только доступные из них ссылки, => недостижимые объекты не попадают в новое пространство памяти, поэтому отдельно искать и освобождать их не требуется

4. После завершения сборки пространства меняются местами. Новым рабочим пространством становится бывшее `to-space`, в котором находятся скопированные достижимые объекты

## Этап 3. Generational GC

*код для этого этапа лежит в файле [generational_gc.cpp](./generational_gc.cpp)*

Для тестирования я добавила выводы в функции `majorGC` и `minorGC`. Вот результаты тестирования:

```
MEMORY STATE
Nursery: 1 2 3 4 5 
Old generation: 
Remembered set: 

Nursery overflow -> Minor GC
Minor GC completed.
Young objects: 4
Old objects: 0
Remembered set: 0

MEMORY STATE
Nursery: 1 2 3 4 100 
Old generation: 
Remembered set: 

Nursery overflow -> Minor GC
Minor GC completed.
Young objects: 0
Old objects: 4
Remembered set: 0

MEMORY STATE
Nursery: 101 
Old generation: 1 2 3 4 
Remembered set: 

Write barrier registered object 4.

Nursery overflow -> Minor GC
Minor GC completed.
Young objects: 1
Old objects: 4
Remembered set: 1

MEMORY STATE
Nursery: 101 106 
Old generation: 1 2 3 4 
Remembered set: 4 

Remembered set test passed.

Nursery overflow -> Minor GC
Minor GC completed.
Young objects: 1
Old objects: 5
Remembered set: 0

Nursery overflow -> Minor GC
Minor GC completed.
Young objects: 0
Old objects: 6
Remembered set: 0

Major GC started
Major GC freed: 0

Promotion test passed.

MEMORY STATE
Nursery: 113 
Old generation: 1 2 3 4 101 200 
Remembered set: 

Major GC started
Major GC freed: 1

Major GC test passed.

MEMORY STATE
Nursery: 113 
Old generation: 1 2 3 4 101 
Remembered set: 

All tests passed!
```

1. `write barrier` необходим для отслеживания ссылок из старого поколения в молодое. Без него Minor GC мог бы не обнаружить молодые объекты, на которые ссылаются старые объекты, и ошибочно удалить их. Он вызывается при изменении ссылки на дочерний объект. Если родитель находится в старом поколении, а дочерний объект — в молодом, родитель добавляется в `remembered set`.

2. Minor GC предназначен для очистки только молодого поколения. Корни позволяют найти непосредственно доступные молодые объекты, а `remembered set` содержит старые объекты, которые ссылаются на молодые.

3. После promotion объект переходит в старое поколение, но его дочерние объекты могут оставаться в молодом поколении. Если не проверить такие ссылки и не добавить promoted-объект в `remembered set`, последующая Minor GC может ошибочно удалить объекты, на которые он ссылается.